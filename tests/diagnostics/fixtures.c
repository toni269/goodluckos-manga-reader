#include "fixtures.h"

#include <stdlib.h>
#include <string.h>

static char *read_fixture(void *context, const char *path)
{
    const struct FixtureFile *files = context;
    for (; files->path; files++) {
        if (strcmp(files->path, path) == 0) {
            return files->content ? strdup(files->content) : NULL;
        }
    }
    return NULL;
}

static int list_fixture(void *context, const char *path, int (*visit)(void *, const char *),
                        void *data)
{
    const struct FixtureFile *files = context;
    for (; files->path; files++) {
        if (strcmp(files->path, path) == 0 && files->content) {
            char *list = strdup(files->content);
            if (!list) {
                return -1;
            }
            int result = 0;
            char *rest = NULL;
            for (char *name = strtok_r(list, "\n", &rest); name;
                 name = strtok_r(NULL, "\n", &rest)) {
                if (visit(data, name) != 0) {
                    result = -1;
                    break;
                }
            }
            free(list);
            return result;
        }
    }
    return -1;
}

static int filesystem_fixture(void *context, const char *path, struct statvfs *info)
{
    (void)context;
    if (strcmp(path, "/media/Test Disk") != 0) {
        return -1;
    }
    *info = (struct statvfs){.f_frsize = 4096, .f_blocks = 2048, .f_bavail = 1024};
    return 0;
}

static int system_fixture(void *context, struct utsname *info)
{
    (void)context;
    strcpy(info->release, "6.1-test");
    strcpy(info->machine, "armv7l");
    return 0;
}

static long cores_fixture(void *context)
{
    (void)context;
    return 2;
}

struct Probe fixture_probe(const struct FixtureFile *files)
{
    return (struct Probe){.context = (void *)files,
                          .read = read_fixture,
                          .list = list_fixture,
                          .filesystem = filesystem_fixture,
                          .system = system_fixture,
                          .cores = cores_fixture,
                          .width = 640,
                          .height = 480};
}
