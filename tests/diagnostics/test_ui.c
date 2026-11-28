#include "diagnostics/view.h"

#include <assert.h>
#include <string.h>

int main(void)
{
    assert(SDL_Init(0) == 0);
    assert(TTF_Init() == 0);
    TTF_Font *font = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 24);
    assert(font);
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(0, 640, 480, 32, SDL_PIXELFORMAT_RGBA32);
    assert(surface);
    SDL_Renderer *renderer = SDL_CreateSoftwareRenderer(surface);
    assert(renderer);
    view_splash(renderer, font);
    Uint32 splash_pixel = ((Uint32 *)surface->pixels)[126 * (surface->pitch / 4) + 248];
    assert(splash_pixel == SDL_MapRGBA(surface->format, 68, 226, 184, 255));

    struct Navigation state = {0};
    struct Snapshot snapshot = {0};
    char value[4001];
    for (size_t i = 0; i < sizeof(value) - 1; i += 2) {
        memcpy(value + i, "é", 2);
    }
    value[sizeof(value) - 1] = 0;
    assert(snapshot_add(&snapshot, SYSTEM, "Long value", value, AVAILABLE) == 0);
    view_render(renderer, font, &snapshot, &state);
    assert(((Uint32 *)surface->pixels)[126 * (surface->pitch / 4) + 248] != splash_pixel);
    state.scroll = 1000000;
    view_render(renderer, font, &snapshot, &state);
    assert(state.scroll > 0 && state.scroll < 1000000);
    SDL_Event event = {.key = {.type = SDL_KEYDOWN, .keysym.sym = SDLK_RIGHT}};
    for (int i = 0; i < CATEGORY_COUNT; i++) {
        assert(view_input(&state, &event));
    }
    assert(state.category == PERIPHERALS);
    event.key.keysym.sym = SDLK_DOWN;
    assert(view_input(&state, &event));
    assert(state.scroll > 0);
    event = (SDL_Event){.cbutton.type = SDL_CONTROLLERBUTTONDOWN,
                        .cbutton.button = SDL_CONTROLLER_BUTTON_DPAD_LEFT};
    assert(view_input(&state, &event));
    assert(state.category == POWER && state.scroll == 0);
    SDL_Event stick = {.caxis = {.type = SDL_CONTROLLERAXISMOTION,
                                 .axis = SDL_CONTROLLER_AXIS_LEFTX,
                                 .value = 8000}};
    assert(view_input(&state, &stick) && state.category == POWER);
    stick.caxis.value = 22000;
    assert(view_input(&state, &stick) && state.category == PERIPHERALS);
    stick.caxis.value = 0;
    assert(view_input(&state, &stick));
    stick.caxis.value = -22000;
    assert(view_input(&state, &stick) && state.category == POWER);
    stick.caxis.axis = SDL_CONTROLLER_AXIS_RIGHTY;
    stick.caxis.value = 22000;
    assert(view_input(&state, &stick) && state.scroll == 32);
    stick.caxis.value = 30000;
    assert(view_input(&state, &stick) && state.scroll == 32);
    state = (struct Navigation){.category = STORAGE};
    stick.caxis.axis = SDL_CONTROLLER_AXIS_LEFTY;
    stick.caxis.timestamp = 100;
    stick.caxis.value = 12000;
    assert(view_input(&state, &stick) && state.scroll == 32);
    view_repeat(&state, 349);
    assert(state.scroll == 32);
    view_repeat(&state, 350);
    assert(state.scroll == 64);
    stick.caxis.timestamp = 370;
    stick.caxis.value = -12000;
    assert(view_input(&state, &stick) && state.scroll == 32);
    view_repeat(&state, 620);
    assert(state.scroll == 0);
    stick.caxis.value = 0;
    assert(view_input(&state, &stick));
    state.scroll = 32;
    view_repeat(&state, 850);
    assert(state.scroll == 32);
    event.cbutton.button = SDL_CONTROLLER_BUTTON_B;
    assert(!view_input(&state, &event));
    event = (SDL_Event){.key = {.type = SDL_KEYDOWN, .keysym.sym = SDLK_ESCAPE}};
    assert(!view_input(&state, &event));
    snapshot_free(&snapshot);
    SDL_DestroyRenderer(renderer);
    SDL_FreeSurface(surface);
    TTF_CloseFont(font);
    TTF_Quit();
    SDL_Quit();
}
