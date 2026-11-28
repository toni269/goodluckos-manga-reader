#include "fixtures.h"

#include <assert.h>
#include <string.h>

static void expect(const struct Snapshot *snapshot, const char *label, const char *value)
{
    for (size_t i = 0; i < snapshot->count; i++) {
        if (!strcmp(snapshot->rows[i].label, label) &&
            !strcmp(reading_value(&snapshot->rows[i]), value)) {
            return;
        }
    }
    assert(!"Expected degraded diagnostic row");
}

int main(void)
{
    const struct FixtureFile files[] = {
        {"/etc/os-release", "ID=buildroot\nVERSION_ID=2024"},
        {"/proc/uptime", "nan"},
        {"/proc/meminfo", "MemTotal: 99999999999999999999999999 kB\nMemAvailable: 0 kB"},
        {"/sys/class/block", ""},
        {"/proc/self/mountinfo", "broken\n36 35 1:1 / /mnt/disk rw - ext4 /dev/disk rw"},
        {"/sys/class/power_supply", "battery"},
        {"/sys/class/power_supply/battery/type", "Battery"},
        {"/sys/class/power_supply/battery/capacity", "0"},
        {"/sys/class/power_supply/battery/status", "invalid"},
        {"/sys/class/thermal", "thermal_zone0\nthermal_zone1"},
        {"/sys/class/thermal/thermal_zone0/temp", "-1200"},
        {"/sys/class/thermal/thermal_zone1/temp", NULL},
        {"/sys/bus/usb/devices", ""},
        {NULL, NULL},
    };
    struct Snapshot snapshot = {0};
    struct Probe probe = fixture_probe(files);
    probe_system(&snapshot, &probe);
    probe_storage(&snapshot, &probe);
    probe_power(&snapshot, &probe);
    probe_peripherals(&snapshot, &probe);
    expect(&snapshot, "goodluckOS version", "Unavailable");
    expect(&snapshot, "Uptime", "Unavailable");
    expect(&snapshot, "Total memory", "Unavailable");
    expect(&snapshot, "Available memory", "0.00 MiB");
    expect(&snapshot, "Block devices", "None detected");
    expect(&snapshot, "Mounted filesystems", "Unavailable");
    expect(&snapshot, "Mount location", "/mnt/disk");
    expect(&snapshot, "Available space", "Unavailable");
    expect(&snapshot, "Battery level", "0%");
    expect(&snapshot, "Charging state", "Unavailable");
    expect(&snapshot, "thermal_zone0", "-1.2 °C");
    expect(&snapshot, "thermal_zone1", "Unavailable");
    expect(&snapshot, "Controllers", "None detected");
    expect(&snapshot, "Input inventory", "Unavailable");
    snapshot_free(&snapshot);
}
