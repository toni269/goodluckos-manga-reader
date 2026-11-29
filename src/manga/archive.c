#include "archive.h"

#include <SDL_image.h>
#include <ctype.h>
#include <openssl/evp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

enum { MAX_PAGES = 10000, MAX_ENTRY_BYTES = 16 * 1024 * 1024, MAX_PIXELS = 8000000 };

int manga_natural_compare(const char *left, const char *right)
{
    const char *original_left = left;
    const char *original_right = right;
    while (*left && *right) {
        if (isdigit((unsigned char)*left) && isdigit((unsigned char)*right)) {
            while (*left == '0')
                left++;
            while (*right == '0')
                right++;
            size_t a = strspn(left, "0123456789");
            size_t b = strspn(right, "0123456789");
            if (a != b)
                return a < b ? -1 : 1;
            int result = strncmp(left, right, a);
            if (result)
                return result;
            left += a;
            right += b;
        } else {
            int a = tolower((unsigned char)*left++);
            int b = tolower((unsigned char)*right++);
            if (a != b)
                return a - b;
        }
    }
    if (*left != *right)
        return (unsigned char)*left - (unsigned char)*right;
    return strcmp(original_left, original_right);
}

static const char *format(const char *path)
{
    const char *extension = strrchr(path, '.');
    if (!extension)
        return NULL;
    if (!strcasecmp(extension, ".jpg") || !strcasecmp(extension, ".jpeg"))
        return "JPG";
    if (!strcasecmp(extension, ".png"))
        return "PNG";
    if (!strcasecmp(extension, ".webp"))
        return "WEBP";
    return NULL;
}

static int compare_pages(const void *left, const void *right)
{
    const MangaPage *a = left, *b = right;
    int order = manga_natural_compare(a->path, b->path);
    return order ? order : (a->index > b->index) - (a->index < b->index);
}

bool manga_archive_open(MangaArchive *archive, const char *path)
{
    archive->zip = zip_open(path, ZIP_RDONLY, NULL);
    if (!archive->zip)
        return false;
    zip_int64_t entries = zip_get_num_entries(archive->zip, 0);
    if (entries <= 0 || entries > MAX_PAGES) {
        manga_archive_close(archive);
        return false;
    }
    archive->pages = calloc((size_t)entries, sizeof *archive->pages);
    if (!archive->pages) {
        manga_archive_close(archive);
        return false;
    }
    for (zip_int64_t i = 0; i < entries; i++) {
        const char *name = zip_get_name(archive->zip, (zip_uint64_t)i, 0);
        if (name && format(name)) {
            archive->pages[archive->count++] = (MangaPage){(zip_uint64_t)i, name};
        }
    }
    if (!archive->count) {
        manga_archive_close(archive);
        return false;
    }
    qsort(archive->pages, archive->count, sizeof *archive->pages, compare_pages);
    return true;
}

void manga_archive_close(MangaArchive *archive)
{
    if (archive->zip)
        zip_discard(archive->zip);
    free(archive->pages);
    *archive = (MangaArchive){0};
}

void *manga_archive_read(MangaArchive *archive, zip_uint64_t index, size_t limit, size_t *length)
{
    zip_stat_t info;
    if (zip_stat_index(archive->zip, index, 0, &info) != 0 || !(info.valid & ZIP_STAT_SIZE) ||
        !info.size || info.size > limit)
        return NULL;
    zip_file_t *entry = zip_fopen_index(archive->zip, index, 0);
    if (!entry)
        return NULL;
    unsigned char *bytes = malloc((size_t)info.size);
    size_t offset = 0;
    while (bytes && offset < info.size) {
        zip_int64_t read = zip_fread(entry, bytes + offset, info.size - offset);
        if (read <= 0)
            break;
        offset += (size_t)read;
    }
    unsigned char extra;
    bool valid = bytes && offset == info.size && zip_fread(entry, &extra, 1) == 0;
    if (zip_fclose(entry) != 0 || !valid) {
        free(bytes);
        return NULL;
    }
    if (length)
        *length = offset;
    return bytes;
}

static unsigned big_endian(const unsigned char *p, size_t count)
{
    unsigned result = 0;
    for (size_t i = 0; i < count; i++)
        result = (result << 8) | p[i];
    return result;
}

static bool jpeg_size(const unsigned char *bytes, size_t length, unsigned *w, unsigned *h)
{
    if (length < 4 || bytes[0] != 0xff || bytes[1] != 0xd8)
        return false;
    size_t i = 2;
    while (i + 3 < length && bytes[i++] == 0xff) {
        while (i < length && bytes[i] == 0xff)
            i++;
        if (i + 2 >= length)
            return false;
        unsigned marker = bytes[i++];
        if (marker == 0xd9 || marker == 0xda)
            return false;
        unsigned size = big_endian(bytes + i, 2);
        if (size < 2 || size > length - i)
            return false;
        if (marker >= 0xc0 && marker <= 0xcf && marker != 0xc4 && marker != 0xc8 &&
            marker != 0xcc && size >= 8) {
            *h = big_endian(bytes + i + 3, 2);
            *w = big_endian(bytes + i + 5, 2);
            return true;
        }
        i += size;
    }
    return false;
}

/* Check dimensions before a codec can allocate the decoded image. */
static bool image_size(const unsigned char *p, size_t n, const char *type)
{
    unsigned w = 0, h = 0;
    if (!strcmp(type, "PNG") && n >= 24 && !memcmp(p, "\x89PNG\r\n\x1a\n", 8) &&
        !memcmp(p + 12, "IHDR", 4)) {
        w = big_endian(p + 16, 4);
        h = big_endian(p + 20, 4);
    } else if (!strcmp(type, "JPG")) {
        if (!jpeg_size(p, n, &w, &h))
            return false;
    } else if (!strcmp(type, "WEBP") && n >= 30 && !memcmp(p, "RIFF", 4) &&
               !memcmp(p + 8, "WEBP", 4)) {
        if (!memcmp(p + 12, "VP8X", 4)) {
            w = 1u + p[24] + (p[25] << 8) + (p[26] << 16);
            h = 1u + p[27] + (p[28] << 8) + (p[29] << 16);
        } else if (!memcmp(p + 12, "VP8L", 4) && p[20] == 0x2f) {
            w = 1u + p[21] + ((p[22] & 0x3f) << 8);
            h = 1u + (p[22] >> 6) + (p[23] << 2) + ((p[24] & 0xf) << 10);
        } else if (!memcmp(p + 12, "VP8 ", 4) && !memcmp(p + 23, "\x9d\x01\x2a", 3)) {
            w = p[26] + ((p[27] & 0x3f) << 8);
            h = p[28] + ((p[29] & 0x3f) << 8);
        }
    }
    return w && h && w <= MAX_PIXELS / h;
}

SDL_Surface *manga_archive_decode(MangaArchive *archive, size_t page)
{
    if (page >= archive->count)
        return NULL;
    const char *type = format(archive->pages[page].path);
    size_t length;
    void *bytes = manga_archive_read(archive, archive->pages[page].index, MAX_ENTRY_BYTES, &length);
    SDL_Surface *surface = NULL;
    if (bytes && image_size(bytes, length, type)) {
        SDL_RWops *source = SDL_RWFromConstMem(bytes, (int)length);
        if (source) {
            if (!strcmp(type, "JPG"))
                surface = IMG_LoadJPG_RW(source);
            else if (!strcmp(type, "PNG"))
                surface = IMG_LoadPNG_RW(source);
            else
                surface = IMG_LoadWEBP_RW(source);
            SDL_RWclose(source);
        }
    }
    free(bytes);
    return surface;
}

bool manga_archive_digest(const char *path, char digest[65])
{
    FILE *file = fopen(path, "rb");
    if (!file)
        return false;
    struct stat before, after, current;
    EVP_MD_CTX *context = EVP_MD_CTX_new();
    bool ok = fstat(fileno(file), &before) == 0 && S_ISREG(before.st_mode) && context &&
              EVP_DigestInit_ex(context, EVP_sha256(), NULL) == 1;
    unsigned char buffer[64 * 1024];
    size_t count;
    while (ok && (count = fread(buffer, 1, sizeof buffer, file)) > 0) {
        ok = EVP_DigestUpdate(context, buffer, count) == 1;
    }
    unsigned char bytes[32];
    unsigned length = 0;
    ok = ok && !ferror(file) && fstat(fileno(file), &after) == 0 && stat(path, &current) == 0 &&
         before.st_size == after.st_size && before.st_mtim.tv_sec == after.st_mtim.tv_sec &&
         before.st_mtim.tv_nsec == after.st_mtim.tv_nsec && current.st_dev == after.st_dev &&
         current.st_ino == after.st_ino && current.st_size == after.st_size &&
         current.st_mtim.tv_sec == after.st_mtim.tv_sec &&
         current.st_mtim.tv_nsec == after.st_mtim.tv_nsec &&
         EVP_DigestFinal_ex(context, bytes, &length) == 1 && length == sizeof bytes;
    EVP_MD_CTX_free(context);
    fclose(file);
    if (!ok)
        return false;
    static const char hex[] = "0123456789abcdef";
    for (size_t i = 0; i < sizeof bytes; i++) {
        digest[i * 2] = hex[bytes[i] >> 4];
        digest[i * 2 + 1] = hex[bytes[i] & 15];
    }
    digest[64] = '\0';
    return true;
}
