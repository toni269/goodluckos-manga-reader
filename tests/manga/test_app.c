#include "fixtures.h"

#include <SDL.h>
#include <assert.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <unistd.h>

static bool startup_window_checked;
static SDL_Window *check_startup_window(const char *title, int x, int y, int width, int height,
                                        Uint32 flags);

/* Drive the application's screen handlers without a physical display or controller. */
#define main manga_reader_entry
#define SDL_CreateWindow check_startup_window
#include "../../src/main.c"
#undef SDL_CreateWindow
#undef main

static SDL_Window *check_startup_window(const char *title, int x, int y, int width, int height,
                                        Uint32 flags)
{
    assert(!strcmp(title, "Lector de manga") && manga_language_spanish());
    SDL_Window *window = SDL_CreateWindow(title, x, y, width, height, flags);
    startup_window_checked = true;
    SDL_Event quit = {.type = SDL_QUIT};
    assert(SDL_PushEvent(&quit) == 1);
    return window;
}

static bool press(App *app, MangaAction action) { return handle(app, action, SDL_GetTicks64()); }

static void load_page(App *app, SDL_Renderer *renderer)
{
    Uint64 deadline = SDL_GetTicks64() + 2000;
    while (app->loading && SDL_GetTicks64() < deadline) {
        poll_load(app, renderer);
        SDL_Delay(1);
    }
    assert(!app->loading && app->image_ready && !app->message);
}

static void load_cover(App *app, SDL_Renderer *renderer)
{
    Uint64 deadline = SDL_GetTicks64() + 2000;
    do {
        poll_cover(app, renderer);
        SDL_Delay(1);
    } while (app->cover.thread && SDL_GetTicks64() < deadline);
    assert(!app->cover.thread && app->cover.texture);
}

static void open_library(App *app, const char *home, const char *library)
{
    *app = (App){.cover.index = SIZE_MAX, .legend = true};
    assert(manga_progress_open(&app->progress, home));
    assert(manga_library_scan(&app->library, library) && app->library.count == 2);
    manga_library_enrich(&app->library);
    app->resume = manga_library_resume(&app->library, &app->progress);
    app->focused_resume = app->resume < app->library.count;
}

static void close_library(App *app)
{
    stop_reading(app);
    assert(!app->cover.thread && !app->save_warning);
    SDL_DestroyTexture(app->cover.texture);
    manga_library_free(&app->library);
    manga_progress_close(&app->progress);
}

static void check_label(SDL_Renderer *renderer, TTF_Font *font, const char *label, SDL_Rect area)
{
    /* Compare the painted label with the same text over the expected row background. */
    Uint32 actual[136 * 30], expected[136 * 30];
    assert(area.w == 136 && area.h == 30);
    assert(SDL_RenderReadPixels(renderer, &area, SDL_PIXELFORMAT_RGBA32, actual, 136 * 4) == 0);
    manga_view_clear(renderer);
    manga_view_highlight(renderer, area.y - 5, 472, 39);
    manga_view_text(renderer, font, label, area.x, area.y, area.w);
    assert(SDL_RenderReadPixels(renderer, &area, SDL_PIXELFORMAT_RGBA32, expected, 136 * 4) == 0);
    assert(memcmp(actual, expected, sizeof actual) == 0);
}

int main(void)
{
    char home[] = "/tmp/manga-app-XXXXXX";
    fixture_home(home);
    assert(setenv("XDG_DATA_HOME", home, 1) == 0);
    char library[128], first[128], second[128];
    snprintf(library, sizeof library, "%s/manga", home);
    snprintf(first, sizeof first, "%s/manga/first.cbz", home);
    snprintf(second, sizeof second, "%s/manga/second.cbz", home);
    assert(mkdir(library, 0700) == 0);
    fixture_cbz(first, "<ComicInfo><Series>Sample</Series><Number>1</Number></ComicInfo>", 0);
    fixture_cbz(second, "<ComicInfo><Series>Sample</Series><Number>2</Number></ComicInfo>", 0);

    assert(setenv("LC_ALL", "C", 1) == 0);
    assert(SDL_setenv("SDL_VIDEODRIVER", "dummy", 1) == 0);
    assert(SDL_Init(SDL_INIT_VIDEO) == 0 && TTF_Init() == 0);
    const int codecs = IMG_INIT_JPG | IMG_INIT_PNG | IMG_INIT_WEBP;
    assert((IMG_Init(codecs) & codecs) == codecs);
    SDL_Surface *surface =
        SDL_CreateRGBSurfaceWithFormat(0, MANGA_WIDTH, MANGA_HEIGHT, 32, SDL_PIXELFORMAT_RGBA32);
    assert(surface);
    SDL_Renderer *renderer = SDL_CreateSoftwareRenderer(surface);
    TTF_Font *font = open_font();
    assert(renderer && font);

    App app;
    open_library(&app, home, library);
    assert(!app.focused_resume);
    assert(press(&app, manga_key(SDLK_RETURN)) && app.inside_series);
    assert(press(&app, manga_button(SDL_CONTROLLER_BUTTON_DPAD_DOWN)) && app.selected == 1);
    assert(press(&app, manga_key(SDLK_UP)) && app.selected == 0);
    load_cover(&app, renderer);
    paint(&app, renderer, font);
    check_label(renderer, font, "Unread", (SDL_Rect){350, 67, 136, 30});
    assert(press(&app, manga_button(SDL_CONTROLLER_BUTTON_A)));
    load_page(&app, renderer);
    assert(press(&app, manga_key(SDLK_DOWN)) && app.reader.fit && app.reader.scroll == 0);
    MangaAction down = manga_button(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
    MangaAction up = manga_button(SDL_CONTROLLER_BUTTON_DPAD_UP);
    assert(handle(&app, down, 1000) && app.reader.scroll == 128);
    assert(handle(&app, down, 1040));
    assert(app.scroll_from > 0 && app.scroll_from < 128);
    assert(app.reader.scroll == app.scroll_from + 128);
    assert(handle(&app, up, 1080));
    assert(app.reader.scroll == SDL_max(0, app.scroll_from - 128));
    assert(handle(&app, down, 1120));
    int saved_scroll = app.reader.scroll;
    assert(press(&app, manga_button(SDL_CONTROLLER_BUTTON_B)) && !app.reading);
    paint(&app, renderer, font);
    check_label(renderer, font, "In progress", (SDL_Rect){350, 67, 136, 30});
    close_library(&app);

    open_library(&app, home, library);
    assert(app.focused_resume && app.resume == 0);
    load_cover(&app, renderer);
    paint(&app, renderer, font);
    SDL_Rect focus = {18, 62, 1, 1}, cover_panel = {500, 62, 1, 1};
    Uint8 pixel[4];
    assert(SDL_RenderReadPixels(renderer, &focus, SDL_PIXELFORMAT_RGBA32, pixel, 4) == 0);
    assert(pixel[0] == 135 && pixel[1] == 215 && pixel[2] == 182);
    assert(SDL_RenderReadPixels(renderer, &cover_panel, SDL_PIXELFORMAT_RGBA32, pixel, 4) == 0);
    assert(pixel[0] == 30 && pixel[1] == 36 && pixel[2] == 41);
    assert(press(&app, manga_key(SDLK_RETURN)));
    load_page(&app, renderer);
    assert(app.selected == 0 && app.reader.page == 0 && app.reader.fit &&
           app.reader.scroll == saved_scroll);
    MangaAction next = manga_button(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
    while (app.reader.page + 1 < app.reader.pages) {
        assert(press(&app, next));
        load_page(&app, renderer);
    }
    assert(press(&app, next) && app.finished);
    assert(press(&app, manga_key(SDLK_ESCAPE)) && app.reading && !app.finished);
    assert(press(&app, manga_key(SDLK_ESCAPE)) && !app.reading);
    assert(press(&app, manga_key(SDLK_RETURN)) && app.inside_series);
    paint(&app, renderer, font);
    check_label(renderer, font, "Finished", (SDL_Rect){350, 67, 136, 30});
    assert(press(&app, manga_key(SDLK_F2)) && manga_language_spanish());
    close_library(&app);

    TTF_CloseFont(font);
    SDL_DestroyRenderer(renderer);
    SDL_FreeSurface(surface);
    IMG_Quit();
    TTF_Quit();
    SDL_Quit();

    assert(manga_reader_entry() == 0 && startup_window_checked);

    char state[128], state_dir[128];
    snprintf(state, sizeof state, "%s/manga-reader/progress.json", home);
    snprintf(state_dir, sizeof state_dir, "%s/manga-reader", home);
    assert(unlink(state) == 0 && rmdir(state_dir) == 0);
    assert(unlink(first) == 0 && unlink(second) == 0 && rmdir(library) == 0 && rmdir(home) == 0);
}
