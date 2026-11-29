#include "fixtures.h"
#include "manga/archive.h"
#include "manga/library.h"

#include <SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

int main(void)
{
    char home[] = "/tmp/manga-test-XXXXXX";
    char folder[128], nested[128], path[128], invalid[128], link[128];
    fixture_home(home);
    snprintf(folder, sizeof folder, "%s/manga", home);
    snprintf(nested, sizeof nested, "%s/manga/nested", home);
    snprintf(path, sizeof path, "%s/manga/nested/Chapter.CBZ", home);
    snprintf(invalid, sizeof invalid, "%s/manga/broken.cbz", home);
    snprintf(link, sizeof link, "%s/manga/loop", home);
    assert(mkdir(folder, 0700) == 0 && mkdir(nested, 0700) == 0);
    assert(symlink(folder, link) == 0);
    fixture_cbz(path, NULL, 1);
    FILE *file = fopen(invalid, "w");
    assert(file);
    assert(fputs("invalid zip", file) >= 0 && fclose(file) == 0);

    MangaLibrary library = {0};
    assert(manga_library_scan(&library, folder));
    assert(library.count == 2);
    manga_library_free(&library);

    MangaArchive archive = {0};
    assert(!manga_archive_open(&archive, invalid));
    assert(manga_archive_open(&archive, path));
    assert(archive.count == 4);
    const char *names[] = {"1.jpg", "2.webp", "10.png"};
    const int widths[] = {80, 80, 160};
    for (size_t i = 0; i < 3; i++) {
        assert(strcmp(archive.pages[i].path, names[i]) == 0);
        SDL_Surface *page = manga_archive_decode(&archive, i);
        assert(page && page->w == widths[i]);
        SDL_FreeSurface(page);
    }
    assert(!manga_archive_decode(&archive, 3));
    assert(!manga_archive_decode(&archive, 4));
    assert(!manga_archive_read(&archive, archive.pages[0].index, 8, NULL));
    manga_archive_close(&archive);
    IMG_Quit();
    assert(unlink(link) == 0 && unlink(invalid) == 0 && unlink(path) == 0);
    assert(rmdir(nested) == 0 && rmdir(folder) == 0 && rmdir(home) == 0);
}
