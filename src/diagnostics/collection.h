#ifndef DIAGNOSTICS_COLLECTION_H
#define DIAGNOSTICS_COLLECTION_H

#include "probe.h"

struct Collection;
typedef void (*ProbeOperation)(struct Snapshot *, const struct Probe *);

struct Collection *collection_start(const struct Probe *probe, ProbeOperation operation);
int collection_take(struct Collection *collection, struct Snapshot *snapshot, int deadline);
void collection_release(struct Collection *collection);

#endif
