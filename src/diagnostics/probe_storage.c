#include "probe.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct BlockInventory {
    struct Snapshot *snapshot;
    const struct Probe *probe;
};

static int block_device(void *data, const char *name)
{
    struct BlockInventory *inventory = data;
    char path[512];
    snprintf(path, sizeof(path), "/sys/class/block/%s/dev", name);
    char *number = probe_text(inventory->probe, path);
    int result =
        snapshot_add_reading(inventory->snapshot, (struct Reading){.category = STORAGE,
                                                                   .label = "Block device",
                                                                   .key = "block.device",
                                                                   .value = name,
                                                                   .source = number ? number : name,
                                                                   .kind = BLOCK_DEVICE});
    free(number);
    return result;
}

static const char *find_device(const struct Snapshot *snapshot, const char *number)
{
    for (size_t i = 0; i < snapshot->count; i++) {
        const struct Reading *entry = &snapshot->rows[i];
        if (entry->kind == BLOCK_DEVICE && !strcmp(entry->source, number)) {
            return entry->value;
        }
    }
    return NULL;
}

static void decode_location(char *path)
{
    char *output = path;
    while (*path) {
        if (*path == '\\' && strspn(path + 1, "01234567") >= 3) {
            *output++ = (char)((path[1] - '0') * 64 + (path[2] - '0') * 8 + path[3] - '0');
            path += 4;
        } else {
            *output++ = *path++;
        }
    }
    *output = 0;
}

static void capacity(struct Snapshot *snapshot, struct Reading row, int success,
                     uintmax_t block_size, uintmax_t blocks)
{
    char text[80];
    int valid = success && block_size && blocks <= UINT64_MAX / block_size;
    row.format = UNSIGNED_VALUE;
    row.units = "bytes";
    row.status = valid ? AVAILABLE : UNAVAILABLE;
    row.issue = success && !valid ? INVALID_VALUE : NO_ISSUE;
    if (valid) {
        row.number.integer = block_size * blocks;
        snprintf(text, sizeof(text), "%.2f MiB", (double)row.number.integer / 1048576.0);
        row.value = text;
    } else {
        row.value = NULL;
    }
    snapshot_add_reading(snapshot, row);
}

static int local_filesystem(const char *type)
{
    const char *const local[] = {
        "ext2", "ext3",     "ext4",  "vfat",    "exfat", "ntfs3",    "btrfs", "xfs",
        "f2fs", "squashfs", "erofs", "overlay", "tmpfs", "devtmpfs", "ramfs",
    };
    for (size_t i = 0; i < sizeof(local) / sizeof(*local); i++) {
        if (strcmp(local[i], type) == 0) {
            return 1;
        }
    }
    return 0;
}

void probe_storage(struct Snapshot *snapshot, const struct Probe *probe)
{
    size_t initial = snapshot->count;
    struct BlockInventory inventory = {snapshot, probe};
    int result = probe->list(probe->context, "/sys/class/block", block_device, &inventory);
    if (result || initial == snapshot->count) {
        snapshot_add(snapshot, STORAGE, "Block devices", NULL,
                     result ? (initial == snapshot->count ? UNAVAILABLE : PARTIAL) : EMPTY);
    }
    char *mounts = probe->read(probe->context, "/proc/self/mountinfo");
    size_t found = 0;
    int invalid = 0;
    char *next_line = NULL;
    for (char *line = mounts ? strtok_r(mounts, "\n", &next_line) : NULL; line;
         line = strtok_r(NULL, "\n", &next_line)) {
        char *separator = strstr(line, " - ");
        if (!separator) {
            invalid = 1;
            continue;
        }
        *separator = 0;
        char *rest = NULL;
        char *mount_id = strtok_r(line, " ", &rest);
        char *parent = strtok_r(NULL, " ", &rest);
        char *number = strtok_r(NULL, " ", &rest);
        char *root = strtok_r(NULL, " ", &rest);
        char *location = strtok_r(NULL, " ", &rest);
        if (!mount_id || !*mount_id || strspn(mount_id, "0123456789") != strlen(mount_id) ||
            !parent || !number || !root) {
            invalid = 1;
            continue;
        }
        char *type = strtok_r(separator + 3, " ", &rest);
        char *source = strtok_r(NULL, " ", &rest);
        if (!location || !type || !source) {
            invalid = 1;
            continue;
        }
        decode_location(location);
        decode_location(source);
        struct Reading row = {.category = STORAGE,
                              .kind = MOUNT,
                              .source = mount_id,
                              .related_device = find_device(snapshot, number)};
        row.label = "Mount location";
        row.key = "mount.location";
        row.value = location;
        snapshot_add_reading(snapshot, row);
        row.label = "Filesystem";
        row.key = "mount.filesystem";
        row.value = type;
        snapshot_add_reading(snapshot, row);
        row.label = "Mount source";
        row.key = "mount.source";
        row.value = source;
        snapshot_add_reading(snapshot, row);
        struct statvfs info = {0};
        int success =
            local_filesystem(type) && probe->filesystem(probe->context, location, &info) == 0;
        row.label = "Total space";
        row.key = "mount.total";
        capacity(snapshot, row, success, info.f_frsize, info.f_blocks);
        row.label = "Available space";
        row.key = "mount.available";
        capacity(snapshot, row, success, info.f_frsize, info.f_bavail);
        found++;
    }
    if (!mounts || invalid || !found) {
        snapshot_add(snapshot, STORAGE, "Mounted filesystems", NULL,
                     invalid && found ? PARTIAL : (!mounts || invalid ? UNAVAILABLE : EMPTY));
    }
    free(mounts);
}
