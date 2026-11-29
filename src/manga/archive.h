#ifndef MANGA_ARCHIVE_H
#define MANGA_ARCHIVE_H
#include <SDL.h>
#include <stdbool.h>
#include <zip.h>

typedef struct {
    zip_uint64_t index;
    const char *path;
} MangaPage;

typedef struct {
    zip_t *zip;
    MangaPage *pages;
    size_t count;
} MangaArchive;

int manga_natural_compare(const char *left, const char *right);
bool manga_archive_digest(const char *path, char digest[65]);
bool manga_archive_open(MangaArchive *archive, const char *path);
void manga_archive_close(MangaArchive *archive);
void *manga_archive_read(MangaArchive *archive, zip_uint64_t index, size_t limit, size_t *length);
SDL_Surface *manga_archive_decode(MangaArchive *archive, size_t page);
#endif
