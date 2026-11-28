#include "probe.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static char *read_file(void *context, const char *path)
{
    (void)context;
    FILE *file = fopen(path, "rb");
    if (!file) {
        return NULL;
    }
    char *data = NULL;
    size_t capacity = 0;
    size_t length = 0;
    char chunk[4096];
    size_t count;
    while ((count = fread(chunk, 1, sizeof(chunk), file)) != 0) {
        if (length + count + 1 > capacity) {
            capacity = (length + count + 1) * 2;
            char *expanded = realloc(data, capacity);
            if (!expanded) {
                free(data);
                fclose(file);
                return NULL;
            }
            data = expanded;
        }
        memcpy(data + length, chunk, count);
        length += count;
    }
    if (ferror(file)) {
        free(data);
        data = NULL;
    } else if (data) {
        data[length] = 0;
    } else {
        data = strdup("");
    }
    fclose(file);
    return data;
}

static int list_directory(void *context, const char *path, int (*visit)(void *, const char *),
                          void *data)
{
    (void)context;
    DIR *directory = opendir(path);
    if (!directory) {
        return -1;
    }
    int result = 0;
    for (;;) {
        errno = 0;
        struct dirent *entry = readdir(directory);
        if (!entry) {
            result = errno ? -1 : 0;
            break;
        }
        if (entry->d_name[0] != '.' && visit(data, entry->d_name) != 0) {
            result = -1;
            break;
        }
    }
    closedir(directory);
    return result;
}

static int filesystem(void *context, const char *path, struct statvfs *info)
{
    (void)context;
    return statvfs(path, info);
}

static int system_info(void *context, struct utsname *info)
{
    (void)context;
    return uname(info);
}

static long online_cores(void *context)
{
    (void)context;
    return sysconf(_SC_NPROCESSORS_ONLN);
}

struct Probe linux_probe(void)
{
    return (struct Probe){.read = read_file,
                          .list = list_directory,
                          .filesystem = filesystem,
                          .system = system_info,
                          .cores = online_cores};
}

char *probe_text(const struct Probe *probe, const char *path)
{
    char *text = probe->read(probe->context, path);
    if (!text) {
        return NULL;
    }
    size_t first = 0;
    size_t length = strlen(text);
    while (first < length && isspace((unsigned char)text[first])) {
        first++;
    }
    while (length > first && isspace((unsigned char)text[length - 1])) {
        length--;
    }
    if (length == first) {
        free(text);
        return NULL;
    }
    memmove(text, text + first, length - first);
    text[length - first] = 0;
    return text;
}

void probe_row(struct Snapshot *snapshot, enum Category category, const char *label,
               const char *value)
{
    snapshot_add(snapshot, category, label, value, value && *value ? AVAILABLE : UNAVAILABLE);
}
