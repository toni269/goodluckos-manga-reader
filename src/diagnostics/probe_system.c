#include "probe.h"

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

static char *field(const char *document, const char *key, char delimiter)
{
    if (!document) {
        return NULL;
    }
    size_t key_length = strlen(key);
    for (const char *line = document; *line;) {
        const char *newline = strchr(line, '\n');
        const char *end = newline ? newline : line + strlen(line);
        if ((size_t)(end - line) > key_length && strncmp(line, key, key_length) == 0) {
            const char *start = line + key_length;
            while (start < end && isspace((unsigned char)*start)) {
                start++;
            }
            if (start < end && *start++ == delimiter) {
                while (start < end && isspace((unsigned char)*start)) {
                    start++;
                }
                while (end > start && isspace((unsigned char)end[-1])) {
                    end--;
                }
                if (end - start >= 2 && (*start == '"' || *start == '\'') && end[-1] == *start) {
                    start++;
                    end--;
                }
                return start < end ? strndup(start, (size_t)(end - start)) : NULL;
            }
        }
        line = newline ? newline + 1 : end;
    }
    return NULL;
}

static void memory_row(struct Snapshot *snapshot, const char *document, const char *key,
                       const char *label)
{
    char *value = field(document, key, ':');
    char rendered[64];
    char *end = NULL;
    errno = 0;
    unsigned long long number = value ? strtoull(value, &end, 10) : 0;
    int valid = value && isdigit((unsigned char)value[0]) && !errno;
    if (valid) {
        while (isspace((unsigned char)*end)) {
            end++;
        }
        valid = strcmp(end, "kB") == 0;
    }
    snprintf(rendered, sizeof(rendered), "%.2f MiB", number / 1024.0);
    snapshot_add_reading(snapshot,
                         (struct Reading){.category = PROCESSOR,
                                          .label = label,
                                          .value = valid ? rendered : NULL,
                                          .units = "KiB",
                                          .format = UNSIGNED_VALUE,
                                          .number.integer = number,
                                          .status = valid ? AVAILABLE : UNAVAILABLE,
                                          .issue = !valid && value ? INVALID_VALUE : NO_ISSUE});
    free(value);
}

void probe_system(struct Snapshot *snapshot, const struct Probe *probe)
{
    char *model = probe_text(probe, "/sys/firmware/devicetree/base/model");
    if (!model) {
        model = probe_text(probe, "/proc/device-tree/model");
    }
    if (!model) {
        model = probe_text(probe, "/sys/class/dmi/id/product_name");
    }
    probe_row(snapshot, SYSTEM, "Device model", model);
    free(model);

    char *release = probe->read(probe->context, "/etc/os-release");
    if (!release) {
        release = probe->read(probe->context, "/usr/lib/os-release");
    }
    char *id = field(release, "ID", '=');
    char *version = NULL;
    if (id && strcasecmp(id, "goodluckos") == 0) {
        version = field(release, "VERSION_ID", '=');
        if (!version) {
            version = field(release, "VERSION", '=');
        }
    }
    probe_row(snapshot, SYSTEM, "goodluckOS version", version);
    free(id);
    free(version);
    free(release);

    struct utsname info;
    int available = probe->system(probe->context, &info) == 0;
    probe_row(snapshot, SYSTEM, "Kernel version", available ? info.release : NULL);
    probe_row(snapshot, SYSTEM, "Architecture", available ? info.machine : NULL);

    char rendered[80];
    char *uptime = probe_text(probe, "/proc/uptime");
    char *end = NULL;
    errno = 0;
    double seconds = uptime ? strtod(uptime, &end) : 0;
    available = uptime && end != uptime && (!*end || isspace((unsigned char)*end)) && !errno &&
                isfinite(seconds) && seconds >= 0;
    snprintf(rendered, sizeof(rendered), "%.0f s", floor(seconds));
    snapshot_add_reading(
        snapshot, (struct Reading){.category = SYSTEM,
                                   .label = "Uptime",
                                   .value = available ? rendered : NULL,
                                   .units = "s",
                                   .format = DECIMAL_VALUE,
                                   .number.decimal = seconds,
                                   .status = available ? AVAILABLE : UNAVAILABLE,
                                   .issue = !available && uptime ? INVALID_VALUE : NO_ISSUE});
    free(uptime);

    char *cpu = probe->read(probe->context, "/proc/cpuinfo");
    model = field(cpu, "model name", ':');
    if (!model) {
        model = field(cpu, "Processor", ':');
    }
    probe_row(snapshot, PROCESSOR, "CPU model", model);
    free(model);
    free(cpu);
    long cores = probe->cores(probe->context);
    snprintf(rendered, sizeof(rendered), "%ld", cores);
    snapshot_add_reading(snapshot,
                         (struct Reading){.category = PROCESSOR,
                                          .label = "Online cores",
                                          .value = cores > 0 ? rendered : NULL,
                                          .format = UNSIGNED_VALUE,
                                          .number.integer = cores > 0 ? (uint64_t)cores : 0,
                                          .status = cores > 0 ? AVAILABLE : UNAVAILABLE});
    char *memory = probe->read(probe->context, "/proc/meminfo");
    memory_row(snapshot, memory, "MemTotal", "Total memory");
    memory_row(snapshot, memory, "MemAvailable", "Available memory");
    free(memory);

    snprintf(rendered, sizeof(rendered), "%d × %d px", probe->width, probe->height);
    available = probe->width > 0 && probe->height > 0;
    snapshot_add_reading(snapshot, (struct Reading){.category = DISPLAY,
                                                    .label = "Screen resolution",
                                                    .value = available ? rendered : NULL,
                                                    .units = "px",
                                                    .format = PIXEL_SIZE,
                                                    .number.pixels = {probe->width, probe->height},
                                                    .status = available ? AVAILABLE : UNAVAILABLE});
}
