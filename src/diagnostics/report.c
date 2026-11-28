#include "report.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static int write_snapshot(FILE *file, const struct Snapshot *snapshot)
{
    if (fputs("GA36 Device Diagnostics\n", file) == EOF) {
        return -1;
    }
    for (enum Category category = SYSTEM; category < CATEGORY_COUNT; category++) {
        if (fprintf(file, "\n[%s]\n", category_name(category)) < 0) {
            return -1;
        }
        int found = 0;
        for (size_t i = 0; i < snapshot->count; i++) {
            const struct Reading *reading = &snapshot->rows[i];
            if (reading->category == category) {
                if (fprintf(file, "%s: %s\n", reading->label, reading_value(reading)) < 0) {
                    return -1;
                }
                found = 1;
            }
        }
        if (!found && fputs("Unavailable\n", file) == EOF) {
            return -1;
        }
    }
    return 0;
}

int report_save(const struct Snapshot *snapshot, const char *directory,
                char name[static REPORT_NAME_SIZE])
{
    time_t now = time(NULL);
    struct tm local;
    char stamp[24];
    if (!directory || !*directory || now == (time_t)-1 || !localtime_r(&now, &local) ||
        !strftime(stamp, sizeof(stamp), "%Y%m%d-%H%M%S", &local)) {
        return -1;
    }

    int folder = open(directory, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (folder < 0) {
        return -1;
    }

    char candidate[REPORT_NAME_SIZE];
    int output = -1;
    for (int sequence = 0; sequence < 100; sequence++) {
        snprintf(candidate, sizeof(candidate), "diagnostics-%s-%02d.txt", stamp, sequence);
        output = openat(folder, candidate, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
        if (output >= 0 || errno != EEXIST) {
            break;
        }
    }
    if (output < 0) {
        close(folder);
        return -1;
    }

    int result = -1;
    FILE *file = fdopen(output, "w");
    if (file) {
        result = write_snapshot(file, snapshot);
        if (fclose(file) != 0) {
            result = -1;
        }
    } else {
        close(output);
    }
    if (result == 0) {
        strcpy(name, candidate);
    } else {
        unlinkat(folder, candidate, 0);
    }
    close(folder);
    return result;
}
