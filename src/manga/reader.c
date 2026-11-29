#include "reader.h"

#include <limits.h>
#include <math.h>

MangaAction manga_key(SDL_Keycode key)
{
    switch (key) {
    case SDLK_UP:
        return MANGA_UP;
    case SDLK_DOWN:
        return MANGA_DOWN;
    case SDLK_LEFT:
        return MANGA_LEFT;
    case SDLK_RIGHT:
        return MANGA_RIGHT;
    case SDLK_RETURN:
        return MANGA_CONFIRM;
    case SDLK_ESCAPE:
        return MANGA_BACK;
    case SDLK_PAGEUP:
        return MANGA_PREVIOUS;
    case SDLK_PAGEDOWN:
        return MANGA_NEXT;
    case SDLK_F1:
        return MANGA_LEGEND;
    case SDLK_F2:
        return MANGA_LANGUAGE;
    case SDLK_TAB:
        return MANGA_SETTINGS;
    default:
        return MANGA_NONE;
    }
}

MangaAction manga_button(Uint8 button)
{
    switch (button) {
    case SDL_CONTROLLER_BUTTON_DPAD_UP:
        return MANGA_UP;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
        return MANGA_DOWN;
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
        return MANGA_LEFT;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
        return MANGA_RIGHT;
    case SDL_CONTROLLER_BUTTON_A:
        return MANGA_CONFIRM;
    case SDL_CONTROLLER_BUTTON_B:
        return MANGA_BACK;
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
        return MANGA_PREVIOUS;
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
        return MANGA_NEXT;
    case SDL_CONTROLLER_BUTTON_Y:
        return MANGA_LEGEND;
    case SDL_CONTROLLER_BUTTON_START:
        return MANGA_LANGUAGE;
    case SDL_CONTROLLER_BUTTON_X:
        return MANGA_SETTINGS;
    default:
        return MANGA_NONE;
    }
}

int manga_scroll_position(int from, int target, Uint64 elapsed)
{
    if (elapsed >= MANGA_SCROLL_MS)
        return target;
    /* Cubic ease-out moves promptly and settles without a hard stop. */
    double remaining = 1.0 - (double)elapsed / MANGA_SCROLL_MS;
    double fraction = 1.0 - remaining * remaining * remaining;
    return (int)round(from + (target - (double)from) * fraction);
}

int manga_reader_scroll_limit(const MangaReader *reader, int width, int height)
{
    if (!reader->fit || width <= 0 || height <= 0)
        return 0;
    double scaled = (double)MANGA_WIDTH * height / width;
    return (int)fmax(0, fmin(INT_MAX - MANGA_HEIGHT, round(scaled) - MANGA_HEIGHT));
}

SDL_Rect manga_reader_viewport(const MangaReader *reader, int width, int height)
{
    if (width <= 0 || height <= 0)
        return (SDL_Rect){0, 0, 0, 0};
    double scale = (double)MANGA_WIDTH / width;
    if (!reader->fit)
        scale = fmin(scale, (double)MANGA_HEIGHT / height);
    int w = (int)fmax(1, round(width * scale));
    int h = (int)fmax(1, fmin(INT_MAX, round(height * scale)));
    int limit = manga_reader_scroll_limit(reader, width, height);
    int y = h <= MANGA_HEIGHT ? (MANGA_HEIGHT - h) / 2 : -SDL_clamp(reader->scroll, 0, limit);
    return (SDL_Rect){(MANGA_WIDTH - w) / 2, y, w, h};
}

MangaAction manga_page_direction(const MangaReader *reader, MangaAction action)
{
    if (action != MANGA_LEFT && action != MANGA_RIGHT)
        return action;
    return (action == MANGA_RIGHT) == reader->left_to_right ? MANGA_NEXT : MANGA_PREVIOUS;
}

MangaResult manga_reader_action(MangaReader *reader, MangaAction action, int width, int height,
                                Uint64 now)
{
    if (action == MANGA_BACK)
        return MANGA_RETURN;
    if (action == MANGA_CONFIRM) {
        reader->fit = !reader->fit;
        reader->scroll = 0;
    }
    if (!reader->fit && action == MANGA_DOWN) {
        reader->fit = true;
        reader->scroll = 0;
        return MANGA_STAY;
    }
    if (reader->fit && (action == MANGA_UP || action == MANGA_DOWN)) {
        int limit = manga_reader_scroll_limit(reader, width, height);
        const int step = 128;
        int delta = action == MANGA_UP ? -SDL_min(step, reader->scroll)
                                       : SDL_min(step, limit - reader->scroll);
        reader->scroll += delta;
    }
    action = manga_page_direction(reader, action);
    if (action == MANGA_NEXT && reader->pages) {
        if (reader->page + 1 >= reader->pages)
            return MANGA_FINISH;
        reader->page++;
    } else if (action == MANGA_PREVIOUS && reader->page) {
        reader->page--;
    } else {
        return MANGA_STAY;
    }
    reader->scroll = 0;
    reader->counter_until = now + 1300;
    return MANGA_TURN;
}
