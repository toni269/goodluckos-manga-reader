#ifndef MANGA_PROGRESS_H
#define MANGA_PROGRESS_H
#include <jansson.h>
#include <stdbool.h>
#include <stddef.h>

typedef struct {
    size_t page;
    double scroll;
    json_int_t sequence;
    bool completed;
    bool fit;
} MangaPosition;

typedef struct {
    bool fit;
    bool left_to_right;
} MangaPreferences;

typedef struct {
    char *path;
    json_t *document;
    bool dirty;
    bool warning;
    bool read_only;
    bool preserve;
} MangaProgress;

bool manga_progress_open(MangaProgress *progress, const char *home);
void manga_progress_close(MangaProgress *progress);
MangaPosition manga_progress_get(const MangaProgress *progress, const char *digest);
bool manga_progress_update(MangaProgress *progress, const char *digest, size_t page, double scroll,
                           bool fit, bool completed);
MangaPreferences manga_progress_preferences(const MangaProgress *progress, const char *key);
bool manga_progress_preference(MangaProgress *progress, const char *key, bool fit,
                               bool left_to_right);
bool manga_progress_save(MangaProgress *progress);
#endif
