#include "progress.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static char *join(const char *base, const char *suffix)
{
    size_t length = strlen(base) + strlen(suffix) + 1;
    char *name = malloc(length);
    if (name)
        snprintf(name, length, "%s%s", base, suffix);
    return name;
}

bool manga_progress_open(MangaProgress *progress, const char *home)
{
    *progress = (MangaProgress){0};
    const char *xdg = getenv("XDG_DATA_HOME");
    bool absolute = xdg && xdg[0] == '/';
    progress->path =
        join(absolute ? xdg : home,
             absolute ? "/manga-reader/progress.json" : "/.local/share/manga-reader/progress.json");
    if (!progress->path)
        return false;
    struct stat info;
    if (stat(progress->path, &info) == 0) {
        if (S_ISREG(info.st_mode) && info.st_size < 8 * 1024 * 1024) {
            progress->document = json_load_file(progress->path, JSON_REJECT_DUPLICATES, NULL);
        }
        json_t *version = json_object_get(progress->document, "version");
        if (json_is_integer(version) && json_integer_value(version) != 1) {
            progress->read_only = true;
            progress->warning = true;
        } else if (json_integer_value(version) == 1 &&
                   json_is_object(json_object_get(progress->document, "chapters")) &&
                   json_is_object(json_object_get(progress->document, "preferences")) &&
                   json_is_integer(json_object_get(progress->document, "sequence"))) {
            return true;
        } else {
            progress->warning = true;
            progress->preserve = true;
        }
        json_decref(progress->document);
    } else if (errno != ENOENT) {
        progress->read_only = true;
        progress->warning = true;
    }
    progress->document =
        json_pack("{s:i,s:i,s:{},s:{}}", "version", 1, "sequence", 0, "chapters", "preferences");
    return progress->document != NULL;
}

void manga_progress_close(MangaProgress *progress)
{
    json_decref(progress->document);
    free(progress->path);
    *progress = (MangaProgress){0};
}

MangaPosition manga_progress_get(const MangaProgress *progress, const char *digest)
{
    if (!digest || !*digest)
        return (MangaPosition){0};
    json_t *record = json_object_get(json_object_get(progress->document, "chapters"), digest);
    json_int_t page = json_integer_value(json_object_get(record, "page"));
    json_int_t sequence = json_integer_value(json_object_get(record, "sequence"));
    if (page <= 0 || (uintmax_t)page > SIZE_MAX || sequence <= 0)
        return (MangaPosition){0};
    double scroll = json_number_value(json_object_get(record, "scroll"));
    return (MangaPosition){(size_t)page, fmin(1, fmax(0, scroll)), sequence,
                           json_is_true(json_object_get(record, "completed")),
                           json_is_true(json_object_get(record, "fit"))};
}

bool manga_progress_update(MangaProgress *progress, const char *digest, size_t page, double scroll,
                           bool fit, bool completed)
{
    if (!digest || !*digest || !page)
        return false;
#if SIZE_MAX > LLONG_MAX
    if (page > LLONG_MAX)
        return false;
#endif
    json_int_t sequence = json_integer_value(json_object_get(progress->document, "sequence"));
    if (sequence < 0 || sequence == LLONG_MAX)
        return false;
    sequence++;
    completed = completed || manga_progress_get(progress, digest).completed;
    json_t *record = json_pack("{s:I,s:f,s:I,s:b,s:b}", "page", (json_int_t)page, "scroll",
                               fit ? fmin(1, fmax(0, scroll)) : 0.0, "sequence", sequence,
                               "completed", completed, "fit", fit);
    json_t *chapters = json_object_get(progress->document, "chapters");
    bool ok = json_object_set_new(progress->document, "sequence", json_integer(sequence)) == 0 &&
              json_object_set(chapters, digest, record) == 0;
    json_decref(record);
    progress->dirty |= ok;
    return ok;
}

MangaPreferences manga_progress_preferences(const MangaProgress *progress, const char *key)
{
    json_t *record =
        key ? json_object_get(json_object_get(progress->document, "preferences"), key) : NULL;
    return (MangaPreferences){json_is_true(json_object_get(record, "fit")),
                              json_is_true(json_object_get(record, "leftToRight"))};
}

bool manga_progress_preference(MangaProgress *progress, const char *key, bool fit,
                               bool left_to_right)
{
    if (!key || !*key)
        return false;
    json_t *record = json_pack("{s:b,s:b}", "fit", fit, "leftToRight", left_to_right);
    bool ok =
        json_object_set_new(json_object_get(progress->document, "preferences"), key, record) == 0;
    progress->dirty |= ok;
    return ok;
}

static bool create_directories(char *path)
{
    for (char *p = path + 1; *p; p++) {
        if (*p != '/')
            continue;
        *p = '\0';
        bool ok = mkdir(path, 0700) == 0 || errno == EEXIST;
        *p = '/';
        if (!ok)
            return false;
    }
    return true;
}

static bool preserve_invalid(const char *path)
{
    char *backup = join(path, ".invalid");
    char *unique = join(path, ".invalid.XXXXXX");
    if (!backup || !unique) {
        free(backup);
        free(unique);
        return false;
    }
    if (access(backup, F_OK) == 0) {
        int fd = mkstemp(unique);
        if (fd < 0) {
            free(backup);
            free(unique);
            return false;
        }
        close(fd);
        free(backup);
        backup = unique;
        unique = NULL;
    }
    bool ok = rename(path, backup) == 0;
    free(backup);
    free(unique);
    return ok;
}

bool manga_progress_save(MangaProgress *progress)
{
    if (!progress->dirty)
        return true;
    if (!progress->path || progress->read_only)
        return false;
    char *temp = join(progress->path, ".tmp.XXXXXX");
    if (!temp)
        return false;
    bool ok = create_directories(temp);
    /* A sibling temporary file keeps the final rename on the same filesystem. */
    int fd = ok ? mkstemp(temp) : -1;
    ok = fd >= 0;
    if (ok) {
        ok = json_dumpfd(progress->document, fd, JSON_INDENT(2)) == 0 && fsync(fd) == 0;
        if (close(fd) != 0)
            ok = false;
    }
    if (ok && progress->preserve) {
        ok = preserve_invalid(progress->path);
        if (ok)
            progress->preserve = false;
    }
    if (ok)
        ok = rename(temp, progress->path) == 0;
    if (!ok && fd >= 0)
        unlink(temp);
    if (ok) {
        progress->dirty = false;
        char *slash = strrchr(temp, '/');
        if (slash) {
            *slash = '\0';
            int directory = open(temp, O_RDONLY | O_DIRECTORY);
            if (directory >= 0) {
                if (fsync(directory) != 0 && errno != EINVAL && errno != ENOTSUP)
                    ok = false;
                close(directory);
            }
        }
    }
    free(temp);
    return ok;
}
