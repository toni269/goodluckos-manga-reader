#ifndef MANGA_LIBRARY_H
#define MANGA_LIBRARY_H
#include "progress.h"
#include <SDL.h>
#include <stdbool.h>
#include <stddef.h>

typedef struct {
    char *path;
    char *relative;
    char digest[65];
    char *series;
    char *title;
    char *number;
    char *preference_key;
    int volume;
    size_t pages;
    size_t cover;
    bool readable;
} MangaChapter;

typedef struct {
    MangaChapter *chapters;
    size_t count;
} MangaLibrary;

bool manga_library_scan(MangaLibrary *library, const char *root);
void manga_library_enrich(MangaLibrary *library);
size_t manga_library_next(const MangaLibrary *library, size_t current);
size_t manga_library_resume(const MangaLibrary *library, const MangaProgress *progress);
size_t manga_library_group_end(const MangaLibrary *library, size_t start);
const char *manga_chapter_title(const MangaChapter *chapter);
SDL_Surface *manga_chapter_cover(const MangaChapter *chapter);
void manga_library_free(MangaLibrary *library);
#endif
