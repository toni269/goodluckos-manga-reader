#include "manga/library.h"
#include "manga/view.h"

#include <assert.h>
#include <string.h>

int main(void)
{
    MangaChapter entries[] = {
        {.relative = "A.cbz", .series = "Sample", .title = "Opening", .number = "2"},
        {.relative = "B.cbz", .series = "Sample", .title = "Second", .number = "2.5"},
        {.relative = "C.cbz"},
    };
    MangaLibrary library = {.chapters = entries, .count = 3};
    assert(manga_library_group_end(&library, 0) == 2);
    assert(manga_library_group_end(&library, 2) == 3);
    char label[128];
    manga_view_chapter_label(&entries[0], label, sizeof label);
    assert(strstr(label, "2") && strstr(label, "Opening"));
    assert(!strcmp(manga_view_status((MangaPosition){0}), "Unread"));
    assert(!strcmp(manga_view_status((MangaPosition){.page = 1}), "In progress"));
    assert(!strcmp(manga_view_status((MangaPosition){.page = 1, .completed = true}), "Finished"));
}
