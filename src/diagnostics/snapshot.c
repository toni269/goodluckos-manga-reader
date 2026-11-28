#include "snapshot.h"

#include <stdlib.h>
#include <string.h>

static void free_reading(struct Reading *row)
{
    free((void *)row->label);
    free((void *)row->value);
    free((void *)row->key);
    free((void *)row->source);
    free((void *)row->related_device);
}

int snapshot_add_reading(struct Snapshot *snapshot, struct Reading reading)
{
    const char *key = reading.key ? reading.key : reading.label;
    struct Reading owned = reading;
    owned.label = strdup(reading.label);
    owned.value = reading.value ? strdup(reading.value) : NULL;
    owned.key = strdup(key);
    owned.source = reading.source ? strdup(reading.source) : NULL;
    owned.related_device = reading.related_device ? strdup(reading.related_device) : NULL;
    if (!owned.label || !owned.key || (reading.value && !owned.value) ||
        (reading.source && !owned.source) || (reading.related_device && !owned.related_device)) {
        free_reading(&owned);
        return -1;
    }
    if (owned.status == UNAVAILABLE && owned.issue == NO_ISSUE) {
        owned.issue = SOURCE_UNAVAILABLE;
    }
    struct Reading *rows = realloc(snapshot->rows, (snapshot->count + 1) * sizeof(*rows));
    if (!rows) {
        free_reading(&owned);
        return -1;
    }
    snapshot->rows = rows;
    rows[snapshot->count++] = owned;
    return 0;
}

int snapshot_add(struct Snapshot *snapshot, enum Category category, const char *label,
                 const char *value, enum Availability status)
{
    return snapshot_add_reading(
        snapshot,
        (struct Reading){.category = category, .label = label, .value = value, .status = status});
}

void snapshot_free(struct Snapshot *snapshot)
{
    for (size_t i = 0; i < snapshot->count; i++) {
        free_reading(&snapshot->rows[i]);
    }
    free(snapshot->rows);
    *snapshot = (struct Snapshot){0};
}

const char *reading_value(const struct Reading *reading)
{
    if (reading->status == EMPTY) {
        return "None detected";
    }
    return reading->value ? reading->value : "Unavailable";
}

const char *category_name(enum Category category)
{
    static const char *const names[CATEGORY_COUNT] = {
        "Device and system", "Processor and memory",  "Display",
        "Storage",           "Power and temperature", "Peripherals",
    };
    return names[category];
}
