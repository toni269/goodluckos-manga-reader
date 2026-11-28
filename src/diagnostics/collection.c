#include "collection.h"

#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

struct Collection {
    struct Probe probe;
    char **names;
    ProbeOperation operation;
    pthread_mutex_t lock;
    atomic_int references;
    struct Snapshot completed;
    int done;
    int published;
};

void collection_release(struct Collection *collection)
{
    if (!collection || atomic_fetch_sub(&collection->references, 1) != 1) {
        return;
    }
    for (int i = 0; collection->names && i < collection->probe.controller_count; i++) {
        free(collection->names[i]);
    }
    free(collection->names);
    snapshot_free(&collection->completed);
    pthread_mutex_destroy(&collection->lock);
    free(collection);
}

static void *collect_worker(void *argument)
{
    struct Collection *collection = argument;
    const ProbeOperation probes[] = {
        probe_system,
        probe_power,
        probe_peripherals,
        probe_storage,
    };
    size_t operations = collection->operation ? 1 : sizeof(probes) / sizeof(*probes);
    for (size_t i = 0; i < operations; i++) {
        struct Snapshot result = {0};
        ProbeOperation operation = collection->operation ? collection->operation : probes[i];
        operation(&result, &collection->probe);
        pthread_mutex_lock(&collection->lock);
        int stop = collection->published;
        if (!stop) {
            for (size_t row = 0; row < result.count; row++) {
                const struct Reading *reading = &result.rows[row];
                snapshot_add_reading(&collection->completed, *reading);
            }
        }
        pthread_mutex_unlock(&collection->lock);
        snapshot_free(&result);
        if (stop) {
            break;
        }
    }
    pthread_mutex_lock(&collection->lock);
    collection->done = 1;
    pthread_mutex_unlock(&collection->lock);
    collection_release(collection);
    return NULL;
}

struct Collection *collection_start(const struct Probe *probe, ProbeOperation operation)
{
    struct Collection *collection = calloc(1, sizeof(*collection));
    if (!collection) {
        return NULL;
    }
    if (pthread_mutex_init(&collection->lock, NULL) != 0) {
        free(collection);
        return NULL;
    }
    atomic_init(&collection->references, 1);
    collection->operation = operation;
    collection->probe = *probe;
    if (probe->controller_count > 0) {
        collection->names = calloc((size_t)probe->controller_count, sizeof(*collection->names));
        if (!collection->names) {
            collection_release(collection);
            return NULL;
        }
        for (int i = 0; i < probe->controller_count; i++) {
            if (probe->controllers[i]) {
                collection->names[i] = strdup(probe->controllers[i]);
            }
        }
        collection->probe.controllers = (const char *const *)collection->names;
    }
    pthread_attr_t attr;
    if (pthread_attr_init(&attr) != 0) {
        collection_release(collection);
        return NULL;
    }
    int result = pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    if (!result) {
        pthread_t worker;
        atomic_fetch_add(&collection->references, 1);
        result = pthread_create(&worker, &attr, collect_worker, collection);
        if (result) {
            collection_release(collection);
        }
    }
    pthread_attr_destroy(&attr);
    if (result) {
        collection_release(collection);
        return NULL;
    }
    return collection;
}

static void complete_missing_categories(struct Snapshot *snapshot)
{
    const struct {
        enum Category category;
        const char *label;
    } defaults[] = {
        {SYSTEM, "Device model"},
        {SYSTEM, "goodluckOS version"},
        {SYSTEM, "Kernel version"},
        {SYSTEM, "Architecture"},
        {SYSTEM, "Uptime"},
        {PROCESSOR, "CPU model"},
        {PROCESSOR, "Online cores"},
        {PROCESSOR, "Total memory"},
        {PROCESSOR, "Available memory"},
        {DISPLAY, "Screen resolution"},
        {STORAGE, "Block devices"},
        {STORAGE, "Mounted filesystems"},
        {POWER, "Battery level"},
        {POWER, "Charging state"},
        {POWER, "Temperatures"},
        {PERIPHERALS, "Controllers"},
        {PERIPHERALS, "Other peripherals"},
    };
    int present[CATEGORY_COUNT] = {0};
    for (size_t i = 0; i < snapshot->count; i++) {
        present[snapshot->rows[i].category] = 1;
    }
    for (size_t i = 0; i < sizeof(defaults) / sizeof(*defaults); i++) {
        if (!present[defaults[i].category]) {
            snapshot_add_reading(snapshot, (struct Reading){.category = defaults[i].category,
                                                            .label = defaults[i].label,
                                                            .status = UNAVAILABLE,
                                                            .issue = TIMED_OUT});
        }
    }
}

int collection_take(struct Collection *collection, struct Snapshot *snapshot, int deadline)
{
    pthread_mutex_lock(&collection->lock);
    int ready = !collection->published && (collection->done || deadline);
    if (ready) {
        *snapshot = collection->completed;
        collection->completed = (struct Snapshot){0};
        collection->published = 1;
    }
    pthread_mutex_unlock(&collection->lock);
    if (ready && !collection->operation) {
        complete_missing_categories(snapshot);
    }
    return ready;
}
