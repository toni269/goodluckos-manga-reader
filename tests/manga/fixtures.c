#include "fixtures.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <zip.h>

#include "fixture_images.h"

void fixture_home(char *path)
{
    assert(mkdtemp(path));
    assert(setenv("HOME", path, 1) == 0);
    assert(unsetenv("XDG_DATA_HOME") == 0);
}

static void add(zip_t *archive, const char *name, const void *data, size_t size)
{
    zip_source_t *source = zip_source_buffer(archive, data, size, 0);
    assert(source);
    assert(zip_file_add(archive, name, source, ZIP_FL_ENC_UTF_8) >= 0);
}

void fixture_cbz(const char *path, const char *metadata, int broken)
{
    zip_t *archive = zip_open(path, ZIP_CREATE | ZIP_TRUNCATE, NULL);
    assert(archive);
    add(archive, "10.png", fixture_png, sizeof fixture_png);
    add(archive, "2.webp", fixture_webp, sizeof fixture_webp);
    add(archive, "1.jpg", fixture_jpeg, sizeof fixture_jpeg);
    if (metadata) {
        add(archive, "ComicInfo.xml", metadata, strlen(metadata));
    }
    if (broken) {
        add(archive, "20.jpg", "bad image", 9);
    }
    assert(zip_close(archive) == 0);
}

void fixture_corrupt_cbz(const char *path, const char *metadata)
{
    zip_t *archive = zip_open(path, ZIP_CREATE | ZIP_TRUNCATE, NULL);
    assert(archive);
    add(archive, "1.jpg", "bad image", 9);
    add(archive, "ComicInfo.xml", metadata, strlen(metadata));
    assert(zip_close(archive) == 0);
}
