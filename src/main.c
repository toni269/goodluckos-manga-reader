#include <SDL_image.h>
#include <SDL_ttf.h>

#include "manga/archive.h"
#include "manga/i18n.h"
#include "manga/library.h"
#include "manga/reader.h"
#include "manga/view.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { SPLASH_MIN_MS = 1200 };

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

typedef struct {
    SDL_Thread *thread;
    MangaArchive *archive;
    size_t page;
    SDL_Surface *surface;
    SDL_atomic_t done;
    bool active;
} PageLoad;

typedef struct {
    SDL_Texture *texture;
    size_t page;
    int width;
    int height;
    bool loaded;
} CachedPage;

typedef struct {
    SDL_Thread *thread;
    const MangaChapter *chapter;
    SDL_Surface *surface;
    SDL_atomic_t done;
    SDL_Texture *texture;
    size_t index;
    int width;
    int height;
} CoverLoad;

typedef struct {
    MangaLibrary library;
    MangaArchive archive;
    MangaProgress progress;
    MangaPosition opening_position;
    CoverLoad cover;
    size_t resume;
    size_t next_chapter;
    size_t group_start;
    size_t group_end;
    bool inside_series;
    bool focused_resume;
    bool save_warning;
    Uint64 save_after;
    MangaReader reader;
    PageLoad load;
    SDL_Texture *page;
    size_t selected;
    int width;
    int height;
    size_t displayed;
    /* The displayed texture is separate from its two neighbors. The outgoing texture
     * becomes a neighbor so the crossfade and an immediate reverse turn can reuse it. */
    CachedPage neighbors[2];
    MangaReader outgoing;
    size_t fade_page;
    MangaReader fade_view;
    Uint64 fade_start;
    Uint64 scroll_start;
    int scroll_from;
    bool reading;
    bool image_ready;
    bool loading;
    bool finished;
    bool legend;
    const char *message;
} App;

static const char *preference_key(const MangaChapter *chapter)
{
    return chapter->preference_key ? chapter->preference_key : chapter->digest;
}

static void save_now(App *app)
{
    app->save_after = 0;
    if (!manga_progress_save(&app->progress)) {
        app->save_warning = true;
    }
}

static void record_position(App *app, bool completed, bool deferred)
{
    MangaChapter *chapter = &app->library.chapters[app->selected];
    int limit = manga_reader_scroll_limit(&app->reader, app->width, app->height);
    /* Store the destination as a fraction so resume works with a different viewport. */
    double scroll = limit ? (double)app->reader.scroll / limit : 0;
    if (!manga_progress_update(&app->progress, chapter->digest, app->reader.page + 1, scroll,
                               app->reader.fit, completed)) {
        app->save_warning = true;
    }
    if (deferred)
        app->save_after = SDL_GetTicks64() + 350;
    else
        save_now(app);
}

static int decode_cover(void *context)
{
    CoverLoad *load = context;
    SDL_Surface *full = manga_chapter_cover(load->chapter);
    if (full) {
        double ratio = SDL_min(100.0 / full->w, 155.0 / full->h);
        int width = SDL_max(1, (int)(full->w * ratio));
        int height = SDL_max(1, (int)(full->h * ratio));
        load->surface = SDL_CreateRGBSurfaceWithFormat(0, width, height, full->format->BitsPerPixel,
                                                       full->format->format);
        if (load->surface && SDL_BlitScaled(full, NULL, load->surface, NULL) != 0) {
            SDL_FreeSurface(load->surface);
            load->surface = NULL;
        }
        SDL_FreeSurface(full);
    }
    SDL_AtomicSet(&load->done, 1);
    return 0;
}

static void poll_cover(App *app, SDL_Renderer *renderer)
{
    CoverLoad *load = &app->cover;
    if (load->thread && SDL_AtomicGet(&load->done)) {
        SDL_WaitThread(load->thread, NULL);
        load->thread = NULL;
        if (load->surface) {
            load->width = load->surface->w;
            load->height = load->surface->h;
            load->texture = SDL_CreateTextureFromSurface(renderer, load->surface);
            SDL_FreeSurface(load->surface);
            load->surface = NULL;
        }
    }
    size_t selected = app->focused_resume ? app->resume : app->selected;
    if (app->reading || load->thread || selected >= app->library.count || selected == load->index) {
        return;
    }
    SDL_DestroyTexture(load->texture);
    load->texture = NULL;
    load->index = selected;
    load->chapter = &app->library.chapters[selected];
    SDL_AtomicSet(&load->done, 0);
    load->thread = SDL_CreateThread(decode_cover, "manga-cover", load);
}

typedef struct {
    MangaLibrary *library;
    SDL_atomic_t ready;
} LibraryIndex;

static int index_library(void *context)
{
    LibraryIndex *index = context;
    manga_library_enrich(index->library);
    SDL_AtomicSet(&index->ready, 1);
    return 0;
}

static int decode_page(void *context)
{
    PageLoad *load = context;
    /* Publish the decoded surface only after the worker has finished writing it. */
    load->surface = manga_archive_decode(load->archive, load->page);
    SDL_AtomicSet(&load->done, 1);
    return 0;
}

static void finish_load(PageLoad *load)
{
    if (load->thread)
        SDL_WaitThread(load->thread, NULL);
    load->thread = NULL;
    load->active = false;
}

static void start_load(App *app, size_t page)
{
    app->load.active = true;
    app->load.archive = &app->archive;
    app->load.page = page;
    app->load.surface = NULL;
    SDL_AtomicSet(&app->load.done, 0);
    app->load.thread = SDL_CreateThread(decode_page, "manga-page", &app->load);
    if (!app->load.thread)
        decode_page(&app->load);
}

static bool scrolling(const App *app, Uint64 now)
{
    return app->scroll_start && now - app->scroll_start < MANGA_SCROLL_MS;
}

static int visible_scroll(const App *app, Uint64 now)
{
    return scrolling(app, now) ? manga_scroll_position(app->scroll_from, app->reader.scroll,
                                                       now - app->scroll_start)
                               : app->reader.scroll;
}

static void stop_reading(App *app)
{
    save_now(app);
    /* The worker may still be reading the ZIP, so join it before closing the archive. */
    finish_load(&app->load);
    SDL_FreeSurface(app->load.surface);
    app->load.surface = NULL;
    for (size_t i = 0; i < SDL_arraysize(app->neighbors); i++) {
        SDL_DestroyTexture(app->neighbors[i].texture);
        app->neighbors[i] = (CachedPage){0};
    }
    app->fade_start = 0;
    app->scroll_start = 0;
    manga_archive_close(&app->archive);
    SDL_DestroyTexture(app->page);
    app->page = NULL;
    app->reading = false;
    app->finished = false;
    app->loading = false;
    app->image_ready = false;
}

enum { PAGE_FADE_MS = 140 };

static CachedPage *cached_page(App *app, size_t page)
{
    for (size_t i = 0; i < SDL_arraysize(app->neighbors); i++) {
        if (app->neighbors[i].loaded && app->neighbors[i].page == page)
            return &app->neighbors[i];
    }
    return NULL;
}

static bool adjacent(size_t page, size_t other)
{
    return page < other ? other - page == 1 : page - other == 1;
}

static void discard_distant(App *app)
{
    for (size_t i = 0; i < SDL_arraysize(app->neighbors); i++) {
        CachedPage *entry = &app->neighbors[i];
        if (entry->loaded && !adjacent(app->displayed, entry->page)) {
            SDL_DestroyTexture(entry->texture);
            *entry = (CachedPage){0};
        }
    }
}

static void cache_neighbor(App *app, CachedPage image)
{
    if (adjacent(app->displayed, image.page)) {
        for (size_t i = 0; i < SDL_arraysize(app->neighbors); i++) {
            if (!app->neighbors[i].loaded) {
                app->neighbors[i] = image;
                return;
            }
        }
    }
    SDL_DestroyTexture(image.texture);
}

static CachedPage upload_page(SDL_Renderer *renderer, size_t page, SDL_Surface *surface)
{
    CachedPage image = {.page = page, .loaded = true};
    if (!surface)
        return image;
    image.width = surface->w;
    image.height = surface->h;
    SDL_RendererInfo info;
    int max_width = 2048, max_height = 2048;
    if (!SDL_GetRendererInfo(renderer, &info)) {
        if (info.max_texture_width)
            max_width = SDL_min(max_width, info.max_texture_width);
        if (info.max_texture_height)
            max_height = SDL_min(max_height, info.max_texture_height);
    }
    SDL_Surface *upload = surface;
    if (surface->w > max_width || surface->h > max_height) {
        double scale = SDL_min((double)max_width / surface->w, (double)max_height / surface->h);
        int w = SDL_max(1, (int)(surface->w * scale));
        int h = SDL_max(1, (int)(surface->h * scale));
        upload = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
        SDL_Surface *rgba = SDL_ConvertSurfaceFormat(surface, SDL_PIXELFORMAT_RGBA32, 0);
        if (!upload || !rgba || SDL_BlitScaled(rgba, NULL, upload, NULL) != 0) {
            SDL_FreeSurface(upload);
            upload = NULL;
        }
        SDL_FreeSurface(rgba);
    }
    if (upload)
        image.texture = SDL_CreateTextureFromSurface(renderer, upload);
    if (image.texture) {
        /* Interpolate page pixels so fine ink lines do not look jagged when reduced. */
        SDL_SetTextureScaleMode(image.texture, SDL_ScaleModeLinear);
    }
    if (upload != surface)
        SDL_FreeSurface(upload);
    SDL_FreeSurface(surface);
    return image;
}

static void present_page(App *app, CachedPage image)
{
    app->loading = false;
    if (!image.texture) {
        if (app->image_ready)
            app->reader = app->outgoing;
        app->message = "Cannot display page. Press B to go back.";
        return;
    }
    CachedPage old = {app->page, app->displayed, app->width, app->height, app->image_ready};
    app->page = image.texture;
    app->width = image.width;
    app->height = image.height;
    app->displayed = image.page;
    app->image_ready = true;
    /* Free the far neighbor before moving the old page into the adjacent cache. */
    discard_distant(app);
    if (old.loaded) {
        app->fade_page = old.page;
        app->fade_view = app->outgoing;
        cache_neighbor(app, old);
    }
    int limit = manga_reader_scroll_limit(&app->reader, app->width, app->height);
    if (app->opening_position.fit && app->reader.fit)
        app->reader.scroll = (int)(app->opening_position.scroll * limit + 0.5);
    /* Start the fade clock after saving so a slow SD write does not consume the animation. */
    record_position(app, false, false);
    if (old.loaded) {
        app->fade_start = SDL_GetTicks64();
        app->reader.counter_until = app->fade_start + 1300;
    }
    app->opening_position = (MangaPosition){0};
    app->message = NULL;
}

static void poll_load(App *app, SDL_Renderer *renderer)
{
    if (!app->reading || app->finished)
        return;
    if (app->load.active && SDL_AtomicGet(&app->load.done)) {
        finish_load(&app->load);
        size_t page = app->load.page;
        SDL_Surface *surface = app->load.surface;
        app->load.surface = NULL;
        if (app->loading && page == app->reader.page)
            present_page(app, upload_page(renderer, page, surface));
        else if (app->image_ready && adjacent(app->displayed, page))
            cache_neighbor(app, upload_page(renderer, page, surface));
        else
            SDL_FreeSurface(surface);
    }
    if (app->load.active)
        return;
    /* Use one ZIP reader at a time. A requested turn takes priority over further prefetch. */
    if (app->loading)
        start_load(app, app->reader.page);
    else if (app->image_ready) {
        size_t page = app->displayed;
        if (page + 1 < app->reader.pages && !cached_page(app, page + 1))
            start_load(app, page + 1);
        else if (page && !cached_page(app, page - 1))
            start_load(app, page - 1);
    }
}

static void ask_page(App *app)
{
    app->loading = true;
    app->fade_start = 0;
    app->scroll_start = 0;
    app->message = NULL;
    CachedPage *entry = cached_page(app, app->reader.page);
    if (entry) {
        CachedPage image = *entry;
        if (image.texture)
            *entry = (CachedPage){0};
        present_page(app, image);
    } else if (!app->load.active) {
        start_load(app, app->reader.page);
    }
}

static void open_chapter(App *app)
{
    MangaChapter *chapter = &app->library.chapters[app->selected];
    if (!chapter->readable || !manga_archive_open(&app->archive, chapter->path)) {
        app->message = "Cannot open this CBZ. Choose another chapter.";
        return;
    }
    MangaPreferences preference =
        manga_progress_preferences(&app->progress, preference_key(chapter));
    MangaPosition position = manga_progress_get(&app->progress, chapter->digest);
    app->reader = (MangaReader){
        .pages = app->archive.count,
        .page = position.page ? SDL_min(position.page, app->archive.count) - 1 : 0,
        .fit = preference.fit,
        .left_to_right = preference.left_to_right,
    };
    if (position.page <= app->archive.count)
        app->opening_position = position;
    app->reading = true;
    ask_page(app);
}

static void paint(App *app, SDL_Renderer *renderer, TTF_Font *font)
{
    manga_view_clear(renderer);
    if (app->reading && !app->finished) {
        if (app->image_ready) {
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
            SDL_RenderClear(renderer);
            Uint64 now = SDL_GetTicks64();
            MangaReader view = app->loading ? app->outgoing : app->reader;
            if (!app->loading)
                view.scroll = visible_scroll(app, now);
            SDL_Rect area = manga_reader_viewport(&view, app->width, app->height);
            SDL_RenderCopy(renderer, app->page, NULL, &area);
            if (app->fade_start && now - app->fade_start < PAGE_FADE_MS) {
                CachedPage *old = cached_page(app, app->fade_page);
                if (old && old->texture) {
                    Uint8 alpha =
                        (Uint8)((PAGE_FADE_MS - (now - app->fade_start)) * 255 / PAGE_FADE_MS);
                    SDL_Rect old_area =
                        manga_reader_viewport(&app->fade_view, old->width, old->height);
                    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
                    SDL_SetRenderDrawColor(renderer, 0, 0, 0, alpha);
                    /* Fade the outgoing page margins too, where page dimensions differ. */
                    SDL_Rect before = {0, 0, MANGA_WIDTH, SDL_max(0, old_area.y)};
                    int bottom = SDL_min(MANGA_HEIGHT, old_area.y + old_area.h);
                    SDL_Rect after = {0, bottom, MANGA_WIDTH, MANGA_HEIGHT - bottom};
                    SDL_Rect left = {0, before.h, old_area.x, bottom - before.h};
                    int right_edge = old_area.x + old_area.w;
                    SDL_Rect right = {right_edge, before.h, MANGA_WIDTH - right_edge,
                                      bottom - before.h};
                    SDL_Rect bands[] = {before, after, left, right};
                    SDL_RenderFillRects(renderer, bands, (int)SDL_arraysize(bands));
                    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
                    SDL_SetTextureBlendMode(old->texture, SDL_BLENDMODE_BLEND);
                    SDL_SetTextureAlphaMod(old->texture, alpha);
                    SDL_RenderCopy(renderer, old->texture, NULL, &old_area);
                    SDL_SetTextureAlphaMod(old->texture, 255);
                }
            }
            if (now < view.counter_until) {
                char counter[64];
                snprintf(counter, sizeof counter, "%zu / %zu", view.page + 1, view.pages);
                SDL_Rect background = {16, 16, 104, 32};
                SDL_SetRenderDrawColor(renderer, 21, 25, 29, 255);
                SDL_RenderFillRect(renderer, &background);
                manga_view_text(renderer, font, counter, 22, 18, 96);
            }
            if (app->legend) {
                SDL_Rect panel = {0, 411, MANGA_WIDTH, 69};
                SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
                SDL_SetRenderDrawColor(renderer, 21, 25, 29, 245);
                SDL_RenderFillRect(renderer, &panel);
                SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
                manga_view_text(renderer, font,
                                manga_translate("A  View   L1/R1  Page   B  Back   Y  Hide"), 22,
                                415, 596);
                const char *hint = app->reader.fit ? "Up/Down  Scroll   Left/Right  Turn"
                                                   : "Down  Fit width   Left/Right  Turn";
                manga_view_text(renderer, font, manga_translate(hint), 22, 445, 596);
            }
        } else if (app->loading) {
            manga_view_text(renderer, font, manga_translate("Loading page…"), 26, 26, 580);
        }
    } else if (app->finished) {
        manga_view_text(renderer, font, manga_translate("Chapter finished"), 26, 26, 580);
        if (app->next_chapter < app->library.count) {
            manga_view_highlight(renderer, 90, 604, 45);
            manga_view_text(renderer, font,
                            manga_translate(app->reader.left_to_right ? "A / →  Next Chapter"
                                                                      : "A / ←  Next Chapter"),
                            26, 95, 580);
        }
        manga_view_text(renderer, font,
                        manga_translate(app->reader.left_to_right ? "B / ←  Back to last page"
                                                                  : "B / →  Back to last page"),
                        26, 406, 580);
    } else {
        const char *heading =
            app->inside_series ? app->library.chapters[app->group_start].series : "Manga Library";
        manga_view_text(renderer, font, app->inside_series ? heading : manga_translate(heading), 26,
                        18, 580);
        if (!app->library.count) {
            manga_view_text(renderer, font, manga_translate("Copy CBZ chapters to HOME/manga/."),
                            26, 86, 580);
        }
        size_t shown = app->focused_resume ? app->resume : app->selected;
        char label[256];
        int y = 62;
        if (!app->inside_series && app->resume < app->library.count) {
            MangaChapter *chapter = &app->library.chapters[app->resume];
            MangaPosition progress = manga_progress_get(&app->progress, chapter->digest);
            if (app->focused_resume)
                manga_view_highlight(renderer, y, 472, 88);
            manga_view_text(renderer, font, manga_translate("Continue Reading"), 30, y + 3, 458);
            manga_view_chapter_label(chapter, label, sizeof label);
            manga_view_text(renderer, font, label, 30, y + 29, 458);
            snprintf(label, sizeof label, manga_translate("%s%sPage %zu of %zu"),
                     chapter->series ? chapter->series : "", chapter->series ? "  ·  " : "",
                     SDL_min(progress.page, chapter->pages), chapter->pages);
            manga_view_text(renderer, font, label, 30, y + 55, 458);
            y += 92;
        }
        size_t begin = app->inside_series ? app->group_start : 0;
        size_t end = app->inside_series ? app->group_end : app->library.count;
        size_t visible[8];
        size_t count = 0;
        size_t rows = (size_t)((398 - y) / 42);
        for (size_t i = begin; i < end;
             i = app->inside_series ? i + 1 : manga_library_group_end(&app->library, i)) {
            if (count == rows) {
                if (i > app->selected)
                    break;
                memmove(visible, visible + 1, (count - 1) * sizeof *visible);
                count--;
            }
            visible[count++] = i;
        }
        for (size_t row = 0; row < count; row++, y += 42) {
            size_t i = visible[row];
            const MangaChapter *chapter = &app->library.chapters[i];
            if (!app->focused_resume && i == app->selected)
                manga_view_highlight(renderer, y, 472, 39);
            bool series = chapter->series && !app->inside_series;
            if (series)
                SDL_strlcpy(label, chapter->series, sizeof label);
            else
                manga_view_chapter_label(chapter, label, sizeof label);
            manga_view_text(renderer, font, label, 30, y + 5, series ? 455 : 315);
            if (!series) {
                MangaPosition progress = manga_progress_get(&app->progress, chapter->digest);
                manga_view_text(renderer, font, manga_view_status(progress), 350, y + 5, 136);
            }
        }
        if (app->cover.texture && app->cover.index == shown) {
            SDL_Rect panel = {500, 62, 114, 175};
            SDL_SetRenderDrawColor(renderer, 30, 36, 41, 255);
            SDL_RenderFillRect(renderer, &panel);
            SDL_Rect cover = {panel.x + (panel.w - app->cover.width) / 2,
                              panel.y + (panel.h - app->cover.height) / 2, app->cover.width,
                              app->cover.height};
            SDL_RenderCopy(renderer, app->cover.texture, NULL, &cover);
        }
        manga_view_text(renderer, font, manga_translate("A  Open     X  Direction     B  Back"), 26,
                        442, 420);
        manga_view_text(renderer, font, manga_translate("START  Español"), 454, 442, 170);
        if (app->save_warning || app->progress.warning) {
            manga_view_text(renderer, font, manga_translate("Check saved reading progress."), 280,
                            19, 330);
        }
    }
    if (app->message)
        manga_view_text(renderer, font, manga_translate(app->message), 26, 408, 580);
    SDL_RenderPresent(renderer);
}

static bool handle(App *app, MangaAction action, Uint64 now)
{
    if (action == MANGA_NONE)
        return true;
    if (action == MANGA_LEGEND && app->reading) {
        app->legend = !app->legend;
        return true;
    }
    if (action == MANGA_LANGUAGE && !app->reading) {
        manga_language_set(!manga_language_spanish());
        if (json_object_set_new(app->progress.document, "language",
                                json_string(manga_language_spanish() ? "es" : "en")) == 0) {
            app->progress.dirty = true;
            save_now(app);
        } else {
            app->save_warning = true;
        }
        return true;
    }
    if (app->finished)
        action = manga_page_direction(&app->reader, action);
    if (app->finished && (action == MANGA_BACK || action == MANGA_PREVIOUS)) {
        app->finished = false;
        app->reader.counter_until = now + 1300;
        return true;
    }
    if (app->finished && action == MANGA_NEXT && app->next_chapter < app->library.count)
        action = MANGA_CONFIRM;
    size_t shown = app->focused_resume && !app->reading ? app->resume : app->selected;
    if (action == MANGA_SETTINGS && shown < app->library.count) {
        const char *key = preference_key(&app->library.chapters[shown]);
        MangaPreferences pref = manga_progress_preferences(&app->progress, key);
        if (!manga_progress_preference(&app->progress, key, pref.fit, !pref.left_to_right)) {
            app->save_warning = true;
        }
        save_now(app);
        if (app->reading)
            app->reader.left_to_right = !pref.left_to_right;
        else
            app->message =
                pref.left_to_right ? "Direction: right to left" : "Direction: left to right";
        return true;
    }
    if (app->reading) {
        if (action == MANGA_BACK || (app->finished && action == MANGA_CONFIRM)) {
            size_t next = app->next_chapter;
            bool advance = app->finished && action == MANGA_CONFIRM && next < app->library.count;
            stop_reading(app);
            app->message = NULL;
            app->resume = manga_library_resume(&app->library, &app->progress);
            if (advance) {
                app->selected = next;
                open_chapter(app);
            } else if (!app->inside_series) {
                while (app->selected && app->library.chapters[app->selected].series &&
                       manga_library_group_end(&app->library, app->selected - 1) > app->selected) {
                    app->selected--;
                }
            }
        } else if (!app->finished && !app->loading && app->image_ready &&
                   app->displayed == app->reader.page) {
            /* Reuse the visible offset for interrupted scrolling and outgoing page turns. */
            int displayed_scroll = visible_scroll(app, now);
            app->outgoing = app->reader;
            app->outgoing.scroll = displayed_scroll;
            int previous_target = app->reader.scroll;
            bool was_fit = app->reader.fit;
            if (was_fit && (action == MANGA_UP || action == MANGA_DOWN))
                app->reader.scroll = displayed_scroll;
            MangaResult result =
                manga_reader_action(&app->reader, action, app->width, app->height, now);
            if (result == MANGA_TURN)
                ask_page(app);
            else if (result == MANGA_FINISH) {
                record_position(app, true, false);
                app->finished = true;
                app->next_chapter = manga_library_next(&app->library, app->selected);
            } else if (app->reader.fit != was_fit) {
                app->scroll_start = 0;
                const char *key = preference_key(&app->library.chapters[app->selected]);
                if (!manga_progress_preference(&app->progress, key, app->reader.fit,
                                               app->reader.left_to_right))
                    app->save_warning = true;
                record_position(app, false, false);
            } else if (app->reader.scroll != previous_target) {
                app->scroll_from = displayed_scroll;
                app->scroll_start = now;
                record_position(app, false, true);
            }
        }
    } else if (action == MANGA_BACK) {
        if (!app->inside_series)
            return false;
        app->selected = app->group_start;
        app->inside_series = false;
        app->message = NULL;
    } else if (action == MANGA_CONFIRM && shown < app->library.count) {
        if (!app->inside_series && !app->focused_resume && app->library.chapters[shown].series) {
            app->group_start = shown;
            app->group_end = manga_library_group_end(&app->library, shown);
            app->inside_series = true;
        } else {
            app->selected = shown;
            app->focused_resume = false;
            open_chapter(app);
        }
    } else if (action == MANGA_UP && !app->focused_resume) {
        if (app->inside_series && app->selected > app->group_start)
            app->selected--;
        else if (!app->inside_series && app->selected) {
            size_t prior = 0;
            while (manga_library_group_end(&app->library, prior) < app->selected) {
                prior = manga_library_group_end(&app->library, prior);
            }
            app->selected = prior;
        } else if (!app->inside_series && app->resume < app->library.count)
            app->focused_resume = true;
        app->message = NULL;
    } else if (action == MANGA_DOWN) {
        if (app->focused_resume) {
            app->focused_resume = false;
            app->selected = 0;
        } else if (app->inside_series && app->selected + 1 < app->group_end) {
            app->selected++;
        } else if (!app->inside_series) {
            size_t next = manga_library_group_end(&app->library, app->selected);
            if (next < app->library.count)
                app->selected = next;
        }
        app->message = NULL;
    }
    return true;
}

int main(void)
{
    const char *locale = getenv("LC_ALL");
    if (!locale || !*locale)
        locale = getenv("LC_MESSAGES");
    if (!locale || !*locale)
        locale = getenv("LANG");
    manga_language_set(manga_language_is_spanish(locale));
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0 || TTF_Init() != 0) {
        fprintf(stderr, "Cannot initialize manga reader: %s\n", SDL_GetError());
        return 1;
    }
    char *base = SDL_GetBasePath();
    const char *home = getenv("HOME");
    if (base && !strcmp(base, "/home/player/ports/manga-reader/"))
        home = "/home/player";
    if (!home || !*home)
        home = ".";
    App app = {
        .resume = SIZE_MAX, .next_chapter = SIZE_MAX, .cover.index = SIZE_MAX, .legend = true};
    if (!manga_progress_open(&app.progress, home))
        app.save_warning = true;
    const char *language = json_string_value(json_object_get(app.progress.document, "language"));
    if (language)
        manga_language_set(manga_language_is_spanish(language));

    SDL_GameControllerAddMapping(PAD_MAPPING);
    SDL_GameController *controller = open_controller();
    const int codecs = IMG_INIT_JPG | IMG_INIT_PNG | IMG_INIT_WEBP;
    bool codecs_ready = (IMG_Init(codecs) & codecs) == codecs;
    TTF_Font *font = open_font();
    SDL_Window *window = SDL_CreateWindow(manga_translate("Manga Reader"), SDL_WINDOWPOS_CENTERED,
                                          SDL_WINDOWPOS_CENTERED, MANGA_WIDTH, MANGA_HEIGHT, 0);
    SDL_Renderer *renderer =
        window ? SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED) : NULL;
    if (!renderer && window)
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    int status = 1;
    if (!font || !renderer || !codecs_ready) {
        fprintf(stderr, "Cannot start manga reader: %s\n", SDL_GetError());
    } else {
        SDL_RenderSetLogicalSize(renderer, MANGA_WIDTH, MANGA_HEIGHT);
        char *icon_path = NULL;
        if (base) {
            size_t icon_path_size = strlen(base) + sizeof "icon.png";
            icon_path = malloc(icon_path_size);
            if (icon_path)
                snprintf(icon_path, icon_path_size, "%sicon.png", base);
        }
        SDL_Texture *icon = icon_path ? IMG_LoadTexture(renderer, icon_path) : NULL;
        free(icon_path);
        manga_view_splash(renderer, font, icon);
        Uint64 splash_start = SDL_GetTicks64();
        if (icon)
            SDL_DestroyTexture(icon);
        size_t length = strlen(home) + sizeof "/manga";
        char *library = malloc(length);
        if (library) {
            snprintf(library, length, "%s/manga", home);
            if (!manga_library_scan(&app.library, library))
                app.message = "Cannot scan HOME/manga/.";
        }
        bool running = true;
        LibraryIndex index = {.library = &app.library};
        SDL_Thread *indexer = SDL_CreateThread(index_library, "manga-index", &index);
        if (!indexer)
            index_library(&index);
        while (!SDL_AtomicGet(&index.ready) ||
               (running && SDL_GetTicks64() - splash_start < SPLASH_MIN_MS)) {
            SDL_Event event;
            if (SDL_WaitEventTimeout(&event, 16) && event.type == SDL_QUIT)
                running = false;
        }
        if (indexer)
            SDL_WaitThread(indexer, NULL);
        app.resume = manga_library_resume(&app.library, &app.progress);
        app.focused_resume = app.resume < app.library.count;
        free(library);
        while (running) {
            poll_load(&app, renderer);
            poll_cover(&app, renderer);
            if (app.save_after && SDL_GetTicks64() >= app.save_after)
                save_now(&app);
            paint(&app, renderer, font);
            SDL_Event event;
            Uint64 now = SDL_GetTicks64();
            bool animating =
                scrolling(&app, now) || (app.fade_start && now - app.fade_start < PAGE_FADE_MS);
            if (!SDL_WaitEventTimeout(&event, animating ? 16 : 35))
                continue;
            if (event.type == SDL_QUIT)
                break;
            if (event.type == SDL_CONTROLLERDEVICEADDED && !controller)
                controller = open_controller();
            if (event.type == SDL_CONTROLLERDEVICEREMOVED && controller &&
                !SDL_GameControllerGetAttached(controller)) {
                SDL_GameControllerClose(controller);
                controller = open_controller();
            }
            MangaAction action = MANGA_NONE;
            if (event.type == SDL_CONTROLLERBUTTONDOWN)
                action = manga_button(event.cbutton.button);
            if (event.type == SDL_KEYDOWN) {
                action = manga_key(event.key.keysym.sym);
                if (event.key.repeat && (action == MANGA_CONFIRM || action == MANGA_SETTINGS ||
                                         action == MANGA_LEGEND || action == MANGA_LANGUAGE)) {
                    action = MANGA_NONE;
                }
            }
            bool previous_spanish = manga_language_spanish();
            running = handle(&app, action, SDL_GetTicks64());
            if (previous_spanish != manga_language_spanish())
                SDL_SetWindowTitle(window, manga_translate("Manga Reader"));
        }
        stop_reading(&app);
        if (app.cover.thread)
            SDL_WaitThread(app.cover.thread, NULL);
        SDL_FreeSurface(app.cover.surface);
        SDL_DestroyTexture(app.cover.texture);
        manga_library_free(&app.library);
        status = 0;
    }
    manga_progress_close(&app.progress);
    SDL_free(base);
    if (controller)
        SDL_GameControllerClose(controller);
    if (renderer)
        SDL_DestroyRenderer(renderer);
    if (window)
        SDL_DestroyWindow(window);
    if (font)
        TTF_CloseFont(font);
    IMG_Quit();
    TTF_Quit();
    SDL_Quit();
    return status;
}
