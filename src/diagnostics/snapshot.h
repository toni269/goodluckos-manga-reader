#ifndef DIAGNOSTICS_SNAPSHOT_H
#define DIAGNOSTICS_SNAPSHOT_H

#include <stddef.h>
#include <stdint.h>

enum Category { SYSTEM, PROCESSOR, DISPLAY, STORAGE, POWER, PERIPHERALS, CATEGORY_COUNT };

enum Availability { AVAILABLE, UNAVAILABLE, EMPTY, PARTIAL };

enum ValueFormat { TEXT_VALUE, UNSIGNED_VALUE, DECIMAL_VALUE, PIXEL_SIZE };
enum ReadingIssue { NO_ISSUE, SOURCE_UNAVAILABLE, INVALID_VALUE, TIMED_OUT };
enum InventoryKind { NOT_INVENTORY, BLOCK_DEVICE, MOUNT, CONTROLLER, PERIPHERAL, SENSOR };

struct Reading {
    enum Category category;
    const char *label;
    const char *value;
    enum Availability status;
    const char *key;
    const char *source;
    const char *related_device;
    const char *units;
    enum InventoryKind kind;
    enum ReadingIssue issue;
    enum ValueFormat format;
    union {
        uint64_t integer;
        double decimal;
        struct {
            int width, height;
        } pixels;
    } number;
};

struct Snapshot {
    struct Reading *rows;
    size_t count;
};

int snapshot_add_reading(struct Snapshot *snapshot, struct Reading reading);
int snapshot_add(struct Snapshot *snapshot, enum Category category, const char *label,
                 const char *value, enum Availability status);
void snapshot_free(struct Snapshot *snapshot);
const char *category_name(enum Category category);
const char *reading_value(const struct Reading *reading);

#endif
