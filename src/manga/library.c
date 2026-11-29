#include "library.h"

#include "archive.h"
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <expat.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

static bool scan(MangaLibrary *library, const char *root, size_t prefix, unsigned depth)
{
    DIR *directory = opendir(root);
    if (!directory)
        return depth == 0 && errno == ENOENT;
    bool ok = true;
    struct dirent *entry;
    while (ok && (entry = readdir(directory))) {
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, ".."))
            continue;
        size_t length = strlen(root) + strlen(entry->d_name) + 2;
        char *path = malloc(length);
        if (!path) {
            ok = false;
            break;
        }
        snprintf(path, length, "%s/%s", root, entry->d_name);
        struct stat info;
        const char *suffix = strrchr(entry->d_name, '.');
        if (lstat(path, &info) == 0) {
            if (S_ISDIR(info.st_mode) && depth < 64) {
                ok = scan(library, path, prefix, depth + 1);
            } else if (S_ISREG(info.st_mode) && suffix && !strcasecmp(suffix, ".cbz")) {
                MangaChapter *items =
                    realloc(library->chapters, (library->count + 1) * sizeof *items);
                if (items) {
                    library->chapters = items;
                    library->chapters[library->count++] =
                        (MangaChapter){.path = path, .relative = path + prefix, .cover = SIZE_MAX};
                    path = NULL;
                } else {
                    ok = false;
                }
            }
        }
        free(path);
    }
    closedir(directory);
    return ok;
}

static int compare(const void *left, const void *right)
{
    const MangaChapter *a = left, *b = right;
    return manga_natural_compare(a->relative, b->relative);
}

bool manga_library_scan(MangaLibrary *library, const char *root)
{
    struct stat info;
    if (lstat(root, &info) == 0 && !S_ISDIR(info.st_mode))
        return false;
    bool ok = scan(library, root, strlen(root) + 1, 0);
    if (library->count > 1) {
        qsort(library->chapters, library->count, sizeof *library->chapters, compare);
    }
    return ok;
}

void manga_library_free(MangaLibrary *library)
{
    for (size_t i = 0; i < library->count; i++) {
        MangaChapter *chapter = &library->chapters[i];
        free(chapter->path);
        free(chapter->series);
        free(chapter->title);
        free(chapter->number);
        free(chapter->preference_key);
    }
    free(library->chapters);
    *library = (MangaLibrary){0};
}

typedef enum { FIELD_NONE, FIELD_SERIES, FIELD_TITLE, FIELD_NUMBER, FIELD_VOLUME } Field;

typedef struct {
    XML_Parser parser;
    MangaChapter *chapter;
    size_t depth;
    bool root;
    bool pages;
    Field field;
    char text[1024];
    size_t length;
    bool overflow;
} Metadata;

static void XMLCALL reject_doctype(void *ctx, const XML_Char *name, const XML_Char *system_id,
                                   const XML_Char *public_id, int internal)
{
    (void)name;
    (void)system_id;
    (void)public_id;
    (void)internal;
    Metadata *data = ctx;
    XML_StopParser(data->parser, XML_FALSE);
}

static void XMLCALL start_element(void *ctx, const XML_Char *name, const XML_Char **attributes)
{
    Metadata *data = ctx;
    data->depth++;
    if (data->depth == 1)
        data->root = !strcmp(name, "ComicInfo");
    if (!data->root)
        return;
    if (data->depth == 2) {
        data->length = 0;
        data->overflow = false;
        data->pages = !strcmp(name, "Pages");
        if (!strcmp(name, "Series"))
            data->field = FIELD_SERIES;
        else if (!strcmp(name, "Title"))
            data->field = FIELD_TITLE;
        else if (!strcmp(name, "Number"))
            data->field = FIELD_NUMBER;
        else if (!strcmp(name, "Volume"))
            data->field = FIELD_VOLUME;
    }
    if (data->depth != 3 || !data->pages || strcmp(name, "Page") ||
        data->chapter->cover != SIZE_MAX)
        return;
    const char *type = NULL, *image = NULL;
    for (size_t i = 0; attributes[i]; i += 2) {
        if (!strcmp(attributes[i], "Type"))
            type = attributes[i + 1];
        if (!strcmp(attributes[i], "Image"))
            image = attributes[i + 1];
    }
    if (!type || strcmp(type, "FrontCover") || !image || !isdigit((unsigned char)*image))
        return;
    char *end;
    unsigned long index = strtoul(image, &end, 10);
    if (!*end && index < data->chapter->pages)
        data->chapter->cover = (size_t)index;
}

static void XMLCALL characters(void *ctx, const XML_Char *text, int length)
{
    Metadata *data = ctx;
    if (data->depth != 2 || data->field == FIELD_NONE)
        return;
    if ((size_t)length >= sizeof data->text - data->length) {
        data->overflow = true;
        return;
    }
    memcpy(data->text + data->length, text, (size_t)length);
    data->length += (size_t)length;
}

static void XMLCALL end_element(void *ctx, const XML_Char *name)
{
    (void)name;
    Metadata *data = ctx;
    if (data->depth-- != 2)
        return;
    if (!data->overflow && data->field != FIELD_NONE) {
        char *start = data->text;
        char *end = data->text + data->length;
        while (start < end && isspace((unsigned char)*start))
            start++;
        while (start < end && isspace((unsigned char)end[-1]))
            end--;
        *end = '\0';
        char **value = NULL;
        if (data->field == FIELD_SERIES)
            value = &data->chapter->series;
        if (data->field == FIELD_TITLE)
            value = &data->chapter->title;
        if (data->field == FIELD_NUMBER)
            value = &data->chapter->number;
        if (value && !*value && *start)
            *value = strdup(start);
        if (data->field == FIELD_VOLUME && *start) {
            long number = strtol(start, &end, 10);
            if (!*end && number >= 0 && number <= INT_MAX)
                data->chapter->volume = (int)number;
        }
    }
    data->field = FIELD_NONE;
    data->pages = false;
}

static void read_metadata(MangaChapter *chapter, MangaArchive *archive)
{
    zip_int64_t index = zip_name_locate(archive->zip, "ComicInfo.xml", ZIP_FL_NOCASE);
    if (index < 0)
        return;
    size_t length;
    char *xml = manga_archive_read(archive, (zip_uint64_t)index, 256 * 1024, &length);
    if (!xml)
        return;
    XML_Parser parser = XML_ParserCreate(NULL);
    if (parser) {
        Metadata data = {.parser = parser, .chapter = chapter};
        XML_SetUserData(parser, &data);
        XML_SetStartDoctypeDeclHandler(parser, reject_doctype);
        XML_SetElementHandler(parser, start_element, end_element);
        XML_SetCharacterDataHandler(parser, characters);
        if (XML_Parse(parser, xml, (int)length, XML_TRUE) != XML_STATUS_OK) {
            free(chapter->series);
            free(chapter->title);
            free(chapter->number);
            chapter->series = chapter->title = chapter->number = NULL;
            chapter->volume = 0;
            chapter->cover = SIZE_MAX;
        }
        XML_ParserFree(parser);
    }
    free(xml);
}

const char *manga_chapter_title(const MangaChapter *chapter)
{
    if (chapter->title)
        return chapter->title;
    const char *name = strrchr(chapter->relative, '/');
    return name ? name + 1 : chapter->relative;
}

static bool numeric(const char *text, double *result)
{
    char *end;
    if (!text || !*text)
        return false;
    if (strspn(text, "-+.0123456789") != strlen(text))
        return false;
    *result = strtod(text, &end);
    return end != text && !*end && isfinite(*result);
}

static int chapter_compare(const void *left, const void *right)
{
    const MangaChapter *a = left, *b = right;
    if (!!a->series != !!b->series)
        return a->series ? -1 : 1;
    if (a->series) {
        int series = manga_natural_compare(a->series, b->series);
        if (series)
            return series;
        double an, bn;
        bool a_number = numeric(a->number, &an), b_number = numeric(b->number, &bn);
        if (a_number != b_number)
            return a_number ? -1 : 1;
        if (a_number && an != bn)
            return an < bn ? -1 : 1;
        if (!a_number) {
            int order =
                manga_natural_compare(a->number ? a->number : "", b->number ? b->number : "");
            if (order)
                return order;
        }
        if (a->volume != b->volume)
            return a->volume < b->volume ? -1 : 1;
    }
    int title = manga_natural_compare(manga_chapter_title(a), manga_chapter_title(b));
    return title ? title : manga_natural_compare(a->relative, b->relative);
}

static SDL_Surface *decode_cover_or_first(MangaArchive *archive, size_t cover)
{
    SDL_Surface *surface = manga_archive_decode(archive, cover);
    for (size_t i = 0; !surface && i < archive->count; i++) {
        if (i != cover)
            surface = manga_archive_decode(archive, i);
    }
    return surface;
}

void manga_library_enrich(MangaLibrary *library)
{
    for (size_t i = 0; i < library->count; i++) {
        MangaChapter *chapter = &library->chapters[i];
        MangaArchive archive = {0};
        if (!manga_archive_open(&archive, chapter->path))
            continue;
        chapter->pages = archive.count;
        read_metadata(chapter, &archive);
        /* Check only until one page decodes and release it before indexing the next archive. */
        SDL_Surface *page = decode_cover_or_first(&archive, 0);
        chapter->readable = page != NULL;
        SDL_FreeSurface(page);
        manga_archive_close(&archive);
        if (chapter->readable)
            manga_archive_digest(chapter->path, chapter->digest);
        if (chapter->series) {
            size_t length = strlen(chapter->series) + sizeof "series:";
            chapter->preference_key = malloc(length);
            if (chapter->preference_key)
                snprintf(chapter->preference_key, length, "series:%s", chapter->series);
        }
    }
    if (library->count > 1) {
        qsort(library->chapters, library->count, sizeof *library->chapters, chapter_compare);
    }
}

size_t manga_library_group_end(const MangaLibrary *library, size_t start)
{
    if (start >= library->count)
        return library->count;
    const char *series = library->chapters[start].series;
    size_t end = start + 1;
    while (series && end < library->count && library->chapters[end].series &&
           !strcmp(series, library->chapters[end].series))
        end++;
    return end;
}

size_t manga_library_next(const MangaLibrary *library, size_t current)
{
    if (current >= library->count || !library->chapters[current].series)
        return SIZE_MAX;
    size_t end = manga_library_group_end(library, current);
    for (size_t i = current + 1; i < end; i++) {
        if (library->chapters[i].readable &&
            (!library->chapters[current].digest[0] ||
             strcmp(library->chapters[i].digest, library->chapters[current].digest)))
            return i;
    }
    return SIZE_MAX;
}

size_t manga_library_resume(const MangaLibrary *library, const MangaProgress *progress)
{
    size_t result = SIZE_MAX;
    json_int_t sequence = 0;
    for (size_t i = 0; i < library->count; i++) {
        if (!library->chapters[i].readable)
            continue;
        MangaPosition position = manga_progress_get(progress, library->chapters[i].digest);
        if (!position.completed && position.sequence > sequence) {
            result = i;
            sequence = position.sequence;
        }
    }
    return result;
}

SDL_Surface *manga_chapter_cover(const MangaChapter *chapter)
{
    MangaArchive archive = {0};
    if (!manga_archive_open(&archive, chapter->path))
        return NULL;
    SDL_Surface *surface = decode_cover_or_first(&archive, chapter->cover);
    manga_archive_close(&archive);
    return surface;
}
