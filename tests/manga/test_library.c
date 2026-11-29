#include "fixtures.h"
#include "manga/library.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(void)
{
    char home[] = "/tmp/manga-library-XXXXXX";
    fixture_home(home);
    const char *xml[] = {
        "<ComicInfo><Series> Sample </Series><Number>10</Number><Title>Tenth</Title>"
        "<Pages><Page Image=\"2\" Type=\"FrontCover\"/></Pages></ComicInfo>",
        "<ComicInfo><Series>Sample</Series><Number>2.5</Number>"
        "<Pages><Page Image=\"9\" Type=\"FrontCover\"/></Pages></ComicInfo>",
        "<ComicInfo><Series>Sample</Series><Number>2</Number><Volume>1</Volume></ComicInfo>",
        "<!DOCTYPE ComicInfo><ComicInfo><Series>Ignored</Series></ComicInfo>",
    };
    char paths[4][128];
    for (size_t i = 0; i < 4; i++) {
        snprintf(paths[i], sizeof paths[i], "%s/File %zu.cbz", home, i);
        fixture_cbz(paths[i], xml[i], 0);
    }
    MangaLibrary lib = {0};
    assert(manga_library_scan(&lib, home));
    manga_library_enrich(&lib);
    assert(lib.count == 4);
    assert(!strcmp(lib.chapters[0].number, "2") && lib.chapters[0].volume == 1);
    assert(!strcmp(lib.chapters[1].number, "2.5"));
    assert(!strcmp(lib.chapters[2].series, "Sample") && !strcmp(lib.chapters[2].title, "Tenth"));
    assert(!lib.chapters[3].series && !strcmp(manga_chapter_title(&lib.chapters[3]), "File 3.cbz"));
    SDL_Surface *cover = manga_chapter_cover(&lib.chapters[2]);
    assert(cover && cover->w == 160);
    SDL_FreeSurface(cover);
    cover = manga_chapter_cover(&lib.chapters[1]);
    assert(cover && cover->w == 80 && cover->h == 180);
    SDL_FreeSurface(cover);
    manga_library_free(&lib);
    for (size_t i = 0; i < 4; i++)
        assert(unlink(paths[i]) == 0);
    assert(rmdir(home) == 0);
}
