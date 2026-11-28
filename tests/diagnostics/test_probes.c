#include "fixtures.h"

#include <assert.h>
#include <string.h>

static void expect(const struct Snapshot *snapshot, const char *label, const char *value)
{
    for (size_t i = 0; i < snapshot->count; i++) {
        if (strcmp(snapshot->rows[i].label, label) == 0 &&
            strcmp(reading_value(&snapshot->rows[i]), value) == 0) {
            return;
        }
    }
    assert(!"Expected diagnostic row");
}

int main(void)
{
    const struct FixtureFile files[] = {
        {"/proc/device-tree/model", "GA36-MB"},
        {"/etc/os-release", "ID=goodluckos\nVERSION=\"1.2\"\n"},
        {"/proc/uptime", "42.5 30.0"},
        {"/proc/cpuinfo", "Processor : Cortex-A7\n"},
        {"/proc/meminfo", "MemTotal: 524288 kB\nMemAvailable: 262144 kB\n"},
        {"/sys/class/block", "mmcblk0\n"},
        {"/sys/class/block/mmcblk0/dev", "179:1"},
        {"/proc/self/mountinfo",
         "36 35 179:1 / /media/Test\\040Disk rw - ext4 /dev/mmcblk0p1 rw\n"},
        {"/sys/class/power_supply", "battery\n"},
        {"/sys/class/power_supply/battery/type", "Battery"},
        {"/sys/class/power_supply/battery/capacity", "42"},
        {"/sys/class/power_supply/battery/status", "Charging"},
        {"/sys/class/thermal", "thermal_zone0\n"},
        {"/sys/class/thermal/thermal_zone0/type", "CPU"},
        {"/sys/class/thermal/thermal_zone0/temp", "42500"},
        {"/sys/bus/usb/devices", "1-1\n"},
        {"/sys/bus/usb/devices/1-1/product", "Keyboard"},
        {NULL, NULL},
    };
    struct Probe probe = fixture_probe(files);
    const char *controllers[] = {"GA36 controller"};
    probe.controllers = controllers;
    probe.controller_count = 1;
    struct Snapshot snapshot = {0};
    probe_system(&snapshot, &probe);
    probe_storage(&snapshot, &probe);
    probe_power(&snapshot, &probe);
    probe_peripherals(&snapshot, &probe);
    expect(&snapshot, "Device model", "GA36-MB");
    expect(&snapshot, "goodluckOS version", "1.2");
    expect(&snapshot, "Kernel version", "6.1-test");
    expect(&snapshot, "Architecture", "armv7l");
    expect(&snapshot, "Uptime", "42 s");
    expect(&snapshot, "CPU model", "Cortex-A7");
    expect(&snapshot, "Online cores", "2");
    expect(&snapshot, "Total memory", "512.00 MiB");
    expect(&snapshot, "Available memory", "256.00 MiB");
    expect(&snapshot, "Screen resolution", "640 × 480 px");
    expect(&snapshot, "Block device", "mmcblk0");
    expect(&snapshot, "Mount location", "/media/Test Disk");
    expect(&snapshot, "Total space", "8.00 MiB");
    expect(&snapshot, "Available space", "4.00 MiB");
    expect(&snapshot, "Battery level", "42%");
    expect(&snapshot, "Charging state", "Charging");
    expect(&snapshot, "CPU", "42.5 °C");
    expect(&snapshot, "Controller", "GA36 controller");
    expect(&snapshot, "USB peripheral", "Keyboard");
    int matched_mount = 0;
    int matched_temperature = 0;
    int matched_controller = 0;
    for (size_t i = 0; i < snapshot.count; i++) {
        const struct Reading *row = &snapshot.rows[i];
        if (!strcmp(row->label, "Total space")) {
            assert(!strcmp(row->key, "mount.total"));
            assert(!strcmp(row->source, "36"));
            assert(!strcmp(row->related_device, "mmcblk0"));
            assert(row->format == UNSIGNED_VALUE && row->number.integer == 8388608);
            assert(!strcmp(row->units, "bytes"));
            matched_mount++;
        } else if (!strcmp(row->label, "CPU")) {
            assert(!strcmp(row->source, "/sys/class/thermal/thermal_zone0/temp"));
            assert(row->format == DECIMAL_VALUE && row->number.decimal == 42.5);
            matched_temperature++;
        } else if (!strcmp(row->label, "Controller")) {
            assert(!strcmp(row->key, "controller") && row->source);
            matched_controller++;
        }
    }
    assert(matched_mount == 1 && matched_temperature == 1 && matched_controller == 1);
    snapshot_free(&snapshot);
}
