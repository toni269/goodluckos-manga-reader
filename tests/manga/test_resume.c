#include "fixtures.h"
#include "manga/archive.h"
#include "manga/library.h"
#include "manga/progress.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(void)
{
    char home[] = "/tmp/manga-resume-XXXXXX";
    fixture_home(home);
    char first[128], renamed[128], later[128], corrupt[128];
    snprintf(first, sizeof first, "%s/old.cbz", home);
    snprintf(renamed, sizeof renamed, "%s/new.cbz", home);
    snprintf(later, sizeof later, "%s/later.cbz", home);
    snprintf(corrupt, sizeof corrupt, "%s/corrupt.cbz", home);
    fixture_corrupt_cbz(corrupt,
                        "<ComicInfo><Series>Sample</Series><Number>3</Number></ComicInfo>");
    fixture_cbz(first, "<ComicInfo><Series>Sample</Series><Number>2.5</Number></ComicInfo>", 0);
    fixture_cbz(later, "<ComicInfo><Series>Sample</Series><Number>10</Number></ComicInfo>", 0);
    char digest[65], moved[65];
    assert(manga_archive_digest(first, digest));
    assert(rename(first, renamed) == 0);
    assert(manga_archive_digest(renamed, moved) && !strcmp(digest, moved));

    MangaLibrary library = {0};
    assert(manga_library_scan(&library, home) && library.count == 3);
    manga_library_enrich(&library);
    assert(!strcmp(library.chapters[0].digest, digest));
    assert(manga_library_next(&library, 0) == 2 && manga_library_next(&library, 2) == SIZE_MAX);
    assert(!library.chapters[1].readable && library.chapters[2].readable);
    SDL_Surface *cover = manga_chapter_cover(&library.chapters[2]);
    assert(cover);
    SDL_FreeSurface(cover);
    MangaProgress progress;
    assert(manga_progress_open(&progress, home));
    assert(manga_progress_update(&progress, moved, 3, 0.8, true, false));
    assert(manga_library_resume(&library, &progress) == 0);
    assert(manga_progress_get(&progress, digest).scroll == 0.8);
    assert(manga_progress_update(&progress, moved, 3, 0.8, true, true));
    assert(manga_library_resume(&library, &progress) == SIZE_MAX);
    manga_progress_close(&progress);
    manga_library_free(&library);
    assert(unlink(renamed) == 0 && unlink(later) == 0 && unlink(corrupt) == 0);
    assert(rmdir(home) == 0);
}
