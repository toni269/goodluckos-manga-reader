#include "probe.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Inventory {
    struct Snapshot *snapshot;
    const struct Probe *probe;
    int usb_failed;
};

static int usb_device(void *context, const char *name)
{
    struct Inventory *inventory = context;
    if (!isdigit((unsigned char)name[0]) || !strchr(name, '-') || strchr(name, ':')) {
        return 0;
    }
    char path[512];
    snprintf(path, sizeof(path), "/sys/bus/usb/devices/%s/product", name);
    char *product = probe_text(inventory->probe, path);
    snapshot_add_reading(inventory->snapshot, (struct Reading){.category = PERIPHERALS,
                                                               .label = "USB peripheral",
                                                               .key = "usb",
                                                               .source = name,
                                                               .kind = PERIPHERAL,
                                                               .value = product ? product : name});
    free(product);
    return 0;
}

static int input_device(void *context, const char *name)
{
    if (strncmp(name, "input", 5) != 0 || !isdigit((unsigned char)name[5])) {
        return 0;
    }
    struct Inventory *inventory = context;
    char path[512];
    snprintf(path, sizeof(path), "/sys/class/input/%s/id/bustype", name);
    char *bus = probe_text(inventory->probe, path);
    int usb_listed = !inventory->usb_failed && bus && strcmp(bus, "0003") == 0;
    free(bus);
    if (usb_listed) {
        return 0;
    }
    snprintf(path, sizeof(path), "/sys/class/input/%s/name", name);
    char *label = probe_text(inventory->probe, path);
    int controller = 0;
    for (int i = 0; label && i < inventory->probe->controller_count; i++) {
        const char *controller_name = inventory->probe->controllers[i];
        if (controller_name && strcmp(controller_name, label) == 0) {
            controller = 1;
            break;
        }
    }
    if (!controller) {
        snapshot_add_reading(inventory->snapshot, (struct Reading){.category = PERIPHERALS,
                                                                   .label = "Input peripheral",
                                                                   .key = "input",
                                                                   .source = name,
                                                                   .kind = PERIPHERAL,
                                                                   .value = label ? label : name});
    }
    free(label);
    return 0;
}

void probe_peripherals(struct Snapshot *snapshot, const struct Probe *probe)
{
    for (int i = 0; i < probe->controller_count; i++) {
        char id[32];
        snprintf(id, sizeof(id), "sdl:%d", i);
        snapshot_add_reading(
            snapshot, (struct Reading){.category = PERIPHERALS,
                                       .label = "Controller",
                                       .key = "controller",
                                       .source = id,
                                       .kind = CONTROLLER,
                                       .value = probe->controllers[i],
                                       .status = probe->controllers[i] ? AVAILABLE : UNAVAILABLE});
    }
    if (probe->controller_count <= 0) {
        snapshot_add(snapshot, PERIPHERALS, "Controllers", NULL,
                     probe->controller_count == 0 ? EMPTY : UNAVAILABLE);
    }
    struct Inventory inventory = {.snapshot = snapshot, .probe = probe};
    size_t start = snapshot->count;
    inventory.usb_failed =
        probe->list(probe->context, "/sys/bus/usb/devices", usb_device, &inventory) != 0;
    int input_failed = probe->list(probe->context, "/sys/class/input", input_device, &inventory);
    if (inventory.usb_failed) {
        probe_row(snapshot, PERIPHERALS, "USB inventory", NULL);
    }
    if (input_failed) {
        probe_row(snapshot, PERIPHERALS, "Input inventory", NULL);
    }
    if (start == snapshot->count) {
        snapshot_add(snapshot, PERIPHERALS, "Other peripherals", NULL, EMPTY);
    }
}
