#include "probe.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Power {
    struct Snapshot *snapshot;
    const struct Probe *probe;
    int batteries;
    int temperatures;
};

static char *attribute(struct Power *power, const char *group, const char *name, const char *key)
{
    char path[512];
    int length = snprintf(path, sizeof(path), "/sys/class/%s/%s/%s", group, name, key);
    if (length < 0 || (size_t)length >= sizeof(path)) {
        return NULL;
    }
    return probe_text(power->probe, path);
}

static int number(const char *text, long *value)
{
    if (!text) {
        return 0;
    }
    char *end;
    errno = 0;
    *value = strtol(text, &end, 10);
    return !errno && end != text && !*end;
}

static void temperature(struct Power *power, const char *label, const char *value, double divisor,
                        const char *group, const char *device, const char *attribute_name)
{
    char source[768];
    snprintf(source, sizeof(source), "/sys/class/%s/%s/%s", group, device, attribute_name);
    long reading = 0;
    int valid = number(value, &reading);
    char text[80];
    double celsius = reading / divisor;
    snprintf(text, sizeof(text), "%.1f °C", celsius);
    snapshot_add_reading(power->snapshot,
                         (struct Reading){.category = POWER,
                                          .label = label,
                                          .value = valid ? text : NULL,
                                          .key = "temperature",
                                          .source = source,
                                          .units = "°C",
                                          .kind = SENSOR,
                                          .format = DECIMAL_VALUE,
                                          .number.decimal = celsius,
                                          .status = valid ? AVAILABLE : UNAVAILABLE,
                                          .issue = !valid && value ? INVALID_VALUE : NO_ISSUE});
    power->temperatures++;
}

static int battery(void *context, const char *name)
{
    struct Power *power = context;
    char *type = attribute(power, "power_supply", name, "type");
    int is_battery = type && strcmp(type, "Battery") == 0;
    free(type);
    if (!is_battery) {
        return 0;
    }
    power->batteries++;
    if (power->batteries > 1) {
        probe_row(power->snapshot, POWER, "Battery", name);
    }
    char *capacity = attribute(power, "power_supply", name, "capacity");
    long value = 0;
    char text[32];
    int valid = number(capacity, &value) && value >= 0 && value <= 100;
    if (valid) {
        snprintf(text, sizeof(text), "%ld%%", value);
    }
    snapshot_add_reading(power->snapshot,
                         (struct Reading){.category = POWER,
                                          .label = "Battery level",
                                          .key = "battery.level",
                                          .source = name,
                                          .value = valid ? text : NULL,
                                          .units = "%",
                                          .format = UNSIGNED_VALUE,
                                          .number.integer = valid ? (uint64_t)value : 0,
                                          .status = valid ? AVAILABLE : UNAVAILABLE,
                                          .issue = !valid && capacity ? INVALID_VALUE : NO_ISSUE});
    free(capacity);
    char *status = attribute(power, "power_supply", name, "status");
    int known_status = status && (!strcmp(status, "Charging") || !strcmp(status, "Discharging") ||
                                  !strcmp(status, "Not charging") || !strcmp(status, "Full"));
    snapshot_add_reading(
        power->snapshot,
        (struct Reading){.category = POWER,
                         .label = "Charging state",
                         .key = "battery.state",
                         .source = name,
                         .value = known_status ? status : NULL,
                         .status = known_status ? AVAILABLE : UNAVAILABLE,
                         .issue = !known_status && status ? INVALID_VALUE : NO_ISSUE});
    free(status);
    char *heat = attribute(power, "power_supply", name, "temp");
    if (heat) {
        temperature(power, name, heat, 10, "power_supply", name, "temp");
        free(heat);
    }
    return 0;
}

static int thermal_zone(void *context, const char *name)
{
    if (strncmp(name, "thermal_zone", 12) != 0) {
        return 0;
    }
    struct Power *power = context;
    char *type = attribute(power, "thermal", name, "type");
    char *heat = attribute(power, "thermal", name, "temp");
    temperature(power, type ? type : name, heat, 1000, "thermal", name, "temp");
    free(type);
    free(heat);
    return 0;
}

struct Hwmon {
    struct Power *power;
    const char *device;
};

static int hwmon_attribute(void *context, const char *key)
{
    size_t length = strlen(key);
    if (length < 11 || strncmp(key, "temp", 4) != 0 || strcmp(key + length - 6, "_input")) {
        return 0;
    }
    struct Hwmon *sensor = context;
    char label_key[256];
    snprintf(label_key, sizeof(label_key), "%.*s_label", (int)(length - 6), key);
    char *label = attribute(sensor->power, "hwmon", sensor->device, label_key);
    char *value = attribute(sensor->power, "hwmon", sensor->device, key);
    char fallback[512];
    snprintf(fallback, sizeof(fallback), "%s %.*s", sensor->device, (int)(length - 6), key);
    temperature(sensor->power, label ? label : fallback, value, 1000, "hwmon", sensor->device, key);
    free(value);
    free(label);
    return 0;
}

static int hwmon_device(void *context, const char *name)
{
    struct Power *power = context;
    char path[512];
    snprintf(path, sizeof(path), "/sys/class/hwmon/%s", name);
    struct Hwmon sensor = {power, name};
    return power->probe->list(power->probe->context, path, hwmon_attribute, &sensor);
}

void probe_power(struct Snapshot *snapshot, const struct Probe *probe)
{
    struct Power power = {.snapshot = snapshot, .probe = probe};
    probe->list(probe->context, "/sys/class/power_supply", battery, &power);
    if (!power.batteries) {
        probe_row(snapshot, POWER, "Battery level", NULL);
        probe_row(snapshot, POWER, "Charging state", NULL);
    }
    probe->list(probe->context, "/sys/class/thermal", thermal_zone, &power);
    probe->list(probe->context, "/sys/class/hwmon", hwmon_device, &power);
    if (!power.temperatures) {
        probe_row(snapshot, POWER, "Temperatures", NULL);
    }
}
