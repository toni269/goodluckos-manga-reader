#ifndef DIAGNOSTICS_PROBE_H
#define DIAGNOSTICS_PROBE_H

#include "snapshot.h"

#include <sys/statvfs.h>
#include <sys/utsname.h>

struct Probe {
    void *context;
    char *(*read)(void *, const char *);
    int (*list)(void *, const char *, int (*)(void *, const char *), void *);
    int (*filesystem)(void *, const char *, struct statvfs *);
    int (*system)(void *, struct utsname *);
    long (*cores)(void *);
    int width;
    int height;
    const char *const *controllers;
    int controller_count;
};

struct Probe linux_probe(void);
void probe_system(struct Snapshot *snapshot, const struct Probe *probe);
void probe_storage(struct Snapshot *snapshot, const struct Probe *probe);
void probe_power(struct Snapshot *snapshot, const struct Probe *probe);
void probe_peripherals(struct Snapshot *snapshot, const struct Probe *probe);
char *probe_text(const struct Probe *probe, const char *path);
void probe_row(struct Snapshot *snapshot, enum Category category, const char *label,
               const char *value);

#endif
