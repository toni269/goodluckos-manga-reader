#include "diagnostics/report.h"
#include "diagnostics/view.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(void)
{
    char directory[] = "/tmp/ga36-report-test.XXXXXX";
    assert(mkdtemp(directory));
    struct Snapshot snapshot = {0};
    assert(snapshot_add(&snapshot, SYSTEM, "Kernel version", "7.2.9-dirty", AVAILABLE) == 0);
    assert(snapshot_add(&snapshot, POWER, "Battery level", "0%", AVAILABLE) == 0);
    assert(snapshot_add(&snapshot, POWER, "Temperature", NULL, UNAVAILABLE) == 0);
    assert(snapshot_add(&snapshot, PERIPHERALS, "Controllers", NULL, EMPTY) == 0);
    char first[REPORT_NAME_SIZE];
    char second[REPORT_NAME_SIZE];
    assert(report_save(&snapshot, directory, first) == 0);
    assert(report_save(&snapshot, directory, second) == 0);
    assert(strcmp(first, second));
    assert(strstr(first, ".txt"));
    char path[256];
    snprintf(path, sizeof(path), "%s/%s", directory, first);
    FILE *file = fopen(path, "r");
    assert(file);
    char contents[2048];
    size_t length = fread(contents, 1, sizeof(contents) - 1, file);
    contents[length] = 0;
    assert(fclose(file) == 0);
    assert(strstr(contents, "[Device and system]\nKernel version: 7.2.9-dirty"));
    assert(strstr(contents, "[Processor and memory]\nUnavailable"));
    assert(strstr(contents, "[Display]\nUnavailable"));
    assert(strstr(contents, "[Storage]\nUnavailable"));
    assert(
        strstr(contents, "[Power and temperature]\nBattery level: 0%\nTemperature: Unavailable"));
    assert(strstr(contents, "[Peripherals]\nControllers: None detected"));
    assert(report_save(&snapshot, path, second) != 0);
    assert(unlink(path) == 0);
    snprintf(path, sizeof(path), "%s/%s", directory, second);
    assert(unlink(path) == 0);
    assert(rmdir(directory) == 0);
    snapshot_free(&snapshot);

    SDL_Event event = {
        .cbutton = {.type = SDL_CONTROLLERBUTTONDOWN, .button = SDL_CONTROLLER_BUTTON_X}};
    assert(view_save_requested(&event));
    event.cbutton.button = SDL_CONTROLLER_BUTTON_A;
    assert(!view_save_requested(&event));
    event = (SDL_Event){.key = {.type = SDL_KEYDOWN, .keysym.sym = SDLK_F2}};
    assert(view_save_requested(&event));
    event.key.repeat = 1;
    assert(!view_save_requested(&event));
}
