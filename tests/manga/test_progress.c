#include "fixtures.h"
#include "manga/progress.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const char *const key = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";

int main(void)
{
    char home[] = "/tmp/manga-progress-XXXXXX";
    fixture_home(home);
    assert(setenv("XDG_DATA_HOME", "relative", 1) == 0);
    MangaProgress progress;
    assert(manga_progress_open(&progress, home));
    assert(strstr(progress.path, "/.local/share/manga-reader/progress.json"));
    assert(!manga_progress_get(&progress, key).page);
    assert(manga_progress_update(&progress, key, 8, 0.45, true, false));
    assert(manga_progress_preference(&progress, "series:Sample", true, true));
    assert(manga_progress_save(&progress));
    char *path = strdup(progress.path);
    assert(path);
    manga_progress_close(&progress);
    assert(manga_progress_open(&progress, home));
    MangaPosition position = manga_progress_get(&progress, key);
    assert(position.page == 8 && position.scroll == 0.45 && !position.completed && position.fit);
    assert(manga_progress_preferences(&progress, "series:Sample").left_to_right);
    assert(manga_progress_update(&progress, key, 8, 0, true, true));
    assert(manga_progress_update(&progress, key, 1, 0, false, false));
    assert(manga_progress_get(&progress, key).completed);
    manga_progress_close(&progress);

    FILE *file = fopen(path, "w");
    assert(file && fputs("{\"version\":2}", file) >= 0 && fclose(file) == 0);
    assert(manga_progress_open(&progress, home) && progress.read_only);
    assert(manga_progress_update(&progress, key, 1, 0, false, false));
    assert(!manga_progress_save(&progress));
    manga_progress_close(&progress);
    file = fopen(path, "w");
    assert(file && fputs("broken", file) >= 0 && fclose(file) == 0);
    assert(manga_progress_open(&progress, home) && progress.warning);
    assert(manga_progress_update(&progress, key, 1, 0, false, false));
    assert(manga_progress_save(&progress));
    char backup[256];
    snprintf(backup, sizeof backup, "%s.invalid", path);
    assert(unlink(path) == 0 && unlink(backup) == 0);
    manga_progress_close(&progress);
    char directory[256];
    const char *dirs[] = {"/.local/share/manga-reader", "/.local/share", "/.local"};
    for (size_t i = 0; i < sizeof dirs / sizeof dirs[0]; i++) {
        snprintf(directory, sizeof directory, "%s%s", home, dirs[i]);
        assert(rmdir(directory) == 0);
    }
    assert(rmdir(home) == 0);
    free(path);
}
