#include "diagnostics/collection.h"
#include "diagnostics/view.h"

#include <assert.h>
#include <string.h>

static void slow_probe(struct Snapshot *snapshot, const struct Probe *probe)
{
    (void)probe;
    SDL_Delay(500);
    snapshot_add(snapshot, SYSTEM, "Late", "discarded", AVAILABLE);
}

int main(void)
{
    struct Probe probe = {0};
    struct Snapshot snapshot = {0};
    struct Collection *collection = collection_start(&probe, slow_probe);
    assert(collection);
    assert(!collection_take(collection, &snapshot, 0));
    assert(collection_take(collection, &snapshot, 1));
    assert(snapshot.count == 0);
    collection_release(collection);
    struct Navigation state = {0};
    SDL_Event event = {
        .cbutton = {.type = SDL_CONTROLLERBUTTONDOWN, .button = SDL_CONTROLLER_BUTTON_DPAD_RIGHT}};
    assert(view_input(&state, &event));
    assert(state.category == PROCESSOR);
    event.cbutton.button = SDL_CONTROLLER_BUTTON_B;
    assert(!view_input(&state, &event));
    assert(!strcmp(reading_value(&(struct Reading){.status = EMPTY}), "None detected"));
    assert(!strcmp(reading_value(&(struct Reading){.status = UNAVAILABLE}), "Unavailable"));
}
