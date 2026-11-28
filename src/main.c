#include <SDL.h>
#include <SDL_ttf.h>

#include "diagnostics/collection.h"
#include "diagnostics/view.h"

#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

enum { WIDTH = 640, HEIGHT = 480 };

static const char *const FONT_PATHS[] = {
    "/usr/share/fonts/Inter_24pt-Medium.ttf",
    "/home/player/ports/kennel/assets/fonts/Inter-Regular.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
};

static const char *const PAD_MAPPING =
    "1900c621474133362d4d422047616d00,GA36-MB Gamepad,dpleft:b15,rightx:a2,dpright:b16,"
    "rightshoulder:b5,dpdown:b14,righty:a3,leftshoulder:b4,y:b3,x:b2,b:b0,a:b1,dpup:b13,"
    "back:b8,leftstick:b11,start:b9,lefty:a1,guide:b8,lefttrigger:b6,righttrigger:b7,"
    "rightstick:b12,leftx:a0,platform:Linux";

static TTF_Font *open_font(void)
{
    const char *path = SDL_getenv("APP_FONT");
    if (path && *path) {
        return TTF_OpenFont(path, 24);
    }

    for (size_t i = 0; i < SDL_arraysize(FONT_PATHS); ++i) {
        TTF_Font *font = TTF_OpenFont(FONT_PATHS[i], 24);
        if (font) {
            return font;
        }
    }
    return NULL;
}

static SDL_GameController *open_controller(void)
{
    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        if (SDL_IsGameController(i)) {
            SDL_GameController *controller = SDL_GameControllerOpen(i);
            if (controller) {
                return controller;
            }
        }
    }
    return NULL;
}

static struct Collection *start_collection(struct Probe *probe, SDL_Window *window)
{
    SDL_DisplayMode mode;
    if (SDL_GetCurrentDisplayMode(SDL_GetWindowDisplayIndex(window), &mode) == 0) {
        probe->width = mode.w;
        probe->height = mode.h;
    }
    int count = SDL_NumJoysticks();
    const char **names = count > 0 ? calloc((size_t)count, sizeof(*names)) : NULL;
    probe->controllers = names;
    probe->controller_count = count > 0 && !names ? -1 : count < 0 ? -1 : 0;
    for (int i = 0; names && i < count; i++) {
        if (SDL_IsGameController(i)) {
            names[probe->controller_count++] = SDL_GameControllerNameForIndex(i);
        }
    }
    struct Collection *collection = collection_start(probe, NULL);
    free(names);
    return collection;
}

static void save_report(const struct Snapshot *snapshot, struct Navigation *navigation)
{
    const char *home = getenv("HOME");
    char *base = SDL_GetBasePath();
    if (base && strcmp(base, "/home/player/ports/device-diagnostics/") == 0) {
        home = "/home/player";
    }
    SDL_free(base);
    if (!home || !*home) {
        const struct passwd *account = getpwuid(getuid());
        home = account ? account->pw_dir : NULL;
    }
    char filename[REPORT_NAME_SIZE];
    if (report_save(snapshot, home, filename) == 0) {
        snprintf(navigation->report_status, sizeof(navigation->report_status), "Saved: %s",
                 filename);
    } else {
        snprintf(navigation->report_status, sizeof(navigation->report_status),
                 "Could not save TXT in HOME");
    }
}

static int run_app(SDL_Window *window, SDL_Renderer *renderer, TTF_Font *font)
{
    SDL_GameControllerAddMapping(PAD_MAPPING);
    SDL_GameController *controller = open_controller();
    struct Snapshot snapshot = {0};
    struct Navigation navigation = {0};
    struct Probe probe = linux_probe();
    view_splash(renderer, font);
    Uint32 started = SDL_GetTicks();
    struct Collection *collection = start_collection(&probe, window);
    int ready = !collection;
    if (ready) {
        view_render(renderer, font, &snapshot, &navigation);
    }

    for (;;) {
        if (!ready && collection_take(collection, &snapshot, SDL_GetTicks() - started >= 7000)) {
            ready = 1;
            navigation = (struct Navigation){0};
            view_render(renderer, font, &snapshot, &navigation);
        }
        if (ready) {
            int old_scroll = navigation.scroll;
            view_repeat(&navigation, SDL_GetTicks());
            if (old_scroll != navigation.scroll) {
                view_render(renderer, font, &snapshot, &navigation);
            }
        }
        SDL_Event event;
        if (!SDL_WaitEventTimeout(&event, ready ? 45 : 25)) {
            continue;
        }
        if (event.type == SDL_CONTROLLERDEVICEADDED && !controller) {
            controller = open_controller();
        }
        if (event.type == SDL_CONTROLLERDEVICEREMOVED && controller &&
            !SDL_GameControllerGetAttached(controller)) {
            SDL_GameControllerClose(controller);
            controller = open_controller();
        }
        enum Category old_category = navigation.category;
        int old_scroll = navigation.scroll;
        if (!view_input(&navigation, &event)) {
            break;
        }
        int save = ready && view_save_requested(&event);
        if (save) {
            save_report(&snapshot, &navigation);
        }
        if (ready && (save || old_category != navigation.category ||
                      old_scroll != navigation.scroll || event.type == SDL_WINDOWEVENT)) {
            view_render(renderer, font, &snapshot, &navigation);
        }
    }

    if (controller) {
        SDL_GameControllerClose(controller);
    }
    collection_release(collection);
    snapshot_free(&snapshot);
    return 0;
}

int main(void)
{
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }

    int result = 1;
    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    TTF_Font *font = NULL;

    if (TTF_Init() != 0) {
        fprintf(stderr, "TTF_Init: %s\n", TTF_GetError());
        goto cleanup;
    }

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");
    window = SDL_CreateWindow("GA36 Device Diagnostics", SDL_WINDOWPOS_UNDEFINED,
                              SDL_WINDOWPOS_UNDEFINED, WIDTH, HEIGHT, 0);
    if (!window) {
        fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError());
        goto cleanup;
    }

    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!renderer || SDL_RenderSetLogicalSize(renderer, WIDTH, HEIGHT) != 0) {
        fprintf(stderr, "SDL renderer: %s\n", SDL_GetError());
        goto cleanup;
    }
    SDL_ShowCursor(SDL_DISABLE);

    font = open_font();
    if (!font) {
        fprintf(stderr, "TTF_OpenFont (APP_FONT): %s\n", TTF_GetError());
        goto cleanup;
    }

    result = run_app(window, renderer, font);

cleanup:
    if (font)
        TTF_CloseFont(font);
    if (renderer)
        SDL_DestroyRenderer(renderer);
    if (window)
        SDL_DestroyWindow(window);
    if (TTF_WasInit())
        TTF_Quit();
    SDL_Quit();
    return result;
}
