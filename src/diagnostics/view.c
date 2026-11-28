#include "view.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

static const SDL_Color text_color = {235, 242, 248, 255};
static const SDL_Color accent = {68, 226, 184, 255};

static void scroll_step(struct Navigation *state, int direction)
{
    if (direction < 0) {
        state->scroll = SDL_max(0, state->scroll - 32);
    } else if (state->scroll <= INT_MAX - 32) {
        state->scroll += 32;
    }
}

void view_repeat(struct Navigation *state, Uint32 now)
{
    const SDL_GameControllerAxis vertical[] = {SDL_CONTROLLER_AXIS_LEFTY,
                                               SDL_CONTROLLER_AXIS_RIGHTY};
    for (size_t i = 0; i < SDL_arraysize(vertical); i++) {
        SDL_GameControllerAxis axis = vertical[i];
        int direction = state->stick_direction[axis];
        if (direction && SDL_TICKS_PASSED(now, state->stick_repeat_at[axis])) {
            scroll_step(state, direction);
            state->stick_repeat_at[axis] = now + 90;
        }
    }
}

static int stick_key(struct Navigation *state, const SDL_ControllerAxisEvent *event)
{
    int horizontal;
    switch (event->axis) {
    case SDL_CONTROLLER_AXIS_LEFTX:
    case SDL_CONTROLLER_AXIS_RIGHTX:
        horizontal = 1;
        break;
    case SDL_CONTROLLER_AXIS_LEFTY:
    case SDL_CONTROLLER_AXIS_RIGHTY:
        horizontal = 0;
        break;
    default:
        return 0;
    }

    int *previous = &state->stick_direction[event->axis];
    int direction = *previous;
    int activation = horizontal ? 16000 : 11000;
    int release = horizontal ? 10000 : 6500;
    // Release closer to center than activation to avoid repeating around the threshold.
    if (event->value >= activation) {
        direction = 1;
    } else if (event->value <= -activation) {
        direction = -1;
    } else if (abs(event->value) <= release || direction * event->value < 0) {
        direction = 0;
    }
    if (direction == *previous) {
        return 0;
    }
    *previous = direction;
    state->stick_repeat_at[event->axis] = event->timestamp + 250;
    if (!direction) {
        return 0;
    }
    if (horizontal) {
        return direction < 0 ? SDLK_LEFT : SDLK_RIGHT;
    }
    return direction < 0 ? SDLK_UP : SDLK_DOWN;
}

int view_save_requested(const SDL_Event *event)
{
    return (event->type == SDL_CONTROLLERBUTTONDOWN &&
            event->cbutton.button == SDL_CONTROLLER_BUTTON_X) ||
           (event->type == SDL_KEYDOWN && event->key.keysym.sym == SDLK_F2 && !event->key.repeat);
}

int view_input(struct Navigation *state, const SDL_Event *event)
{
    int key = 0;
    if (event->type == SDL_KEYDOWN) {
        key = event->key.keysym.sym;
    } else if (event->type == SDL_CONTROLLERBUTTONDOWN) {
        switch (event->cbutton.button) {
        case SDL_CONTROLLER_BUTTON_B:
            key = SDLK_ESCAPE;
            break;
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
            key = SDLK_LEFT;
            break;
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
            key = SDLK_RIGHT;
            break;
        case SDL_CONTROLLER_BUTTON_DPAD_UP:
            key = SDLK_UP;
            break;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
            key = SDLK_DOWN;
            break;
        default:
            break;
        }
    } else if (event->type == SDL_CONTROLLERAXISMOTION) {
        key = stick_key(state, &event->caxis);
    } else if (event->type == SDL_CONTROLLERDEVICEREMOVED) {
        memset(state->stick_direction, 0, sizeof(state->stick_direction));
    } else if (event->type == SDL_QUIT) {
        return 0;
    }
    if (key == SDLK_ESCAPE) {
        return 0;
    }
    if (key == SDLK_LEFT && state->category > SYSTEM) {
        state->category--;
        state->scroll = 0;
    } else if (key == SDLK_RIGHT && state->category < CATEGORY_COUNT - 1) {
        state->category++;
        state->scroll = 0;
    } else if (key == SDLK_UP) {
        scroll_step(state, -1);
    } else if (key == SDLK_DOWN) {
        scroll_step(state, 1);
    }
    return 1;
}

static void set_color(SDL_Renderer *renderer, SDL_Color color)
{
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
}

static void box(SDL_Renderer *renderer, SDL_Color color, SDL_Rect rect)
{
    set_color(renderer, color);
    SDL_RenderFillRect(renderer, &rect);
}

static void text(SDL_Renderer *renderer, TTF_Font *font, const char *value, SDL_Color color, int x,
                 int y)
{
    SDL_Surface *surface = TTF_RenderUTF8_Blended(font, value, color);
    if (!surface) {
        return;
    }
    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_Rect rect = {x < 0 ? (640 - surface->w) / 2 : x, y, surface->w, surface->h};
    if (texture) {
        SDL_RenderCopy(renderer, texture, NULL, &rect);
        SDL_DestroyTexture(texture);
    }
    SDL_FreeSurface(surface);
}

static void clear(SDL_Renderer *renderer)
{
    set_color(renderer, (SDL_Color){15, 27, 39, 255});
    SDL_RenderClear(renderer);
}

void view_splash(SDL_Renderer *renderer, TTF_Font *font)
{
    clear(renderer);
    box(renderer, accent, (SDL_Rect){248, 126, 144, 96});
    box(renderer, (SDL_Color){15, 27, 39, 255}, (SDL_Rect){257, 135, 126, 78});
    box(renderer, accent, (SDL_Rect){272, 174, 25, 5});
    box(renderer, accent, (SDL_Rect){297, 162, 12, 5});
    box(renderer, accent, (SDL_Rect){309, 162, 5, 28});
    box(renderer, accent, (SDL_Rect){314, 185, 16, 5});
    box(renderer, accent, (SDL_Rect){330, 174, 38, 5});
    text(renderer, font, "GA36 Device Diagnostics", text_color, -1, 250);
    SDL_RenderPresent(renderer);
}

static int wrapped(SDL_Renderer *renderer, TTF_Font *font, const char *value, SDL_Color color,
                   int y, int scroll)
{
    int height = TTF_FontLineSkip(font);
    const char *start = value;
    while (*start) {
        if (*start == '\n') {
            y += height;
            start++;
            continue;
        }
        int fit = 0;
        TTF_MeasureUTF8(font, start, 592, NULL, &fit);
        const char *end = start;
        const char *last_space = NULL;
        for (int i = 0; *end && *end != '\n' && i < SDL_max(1, fit); i++) {
            if (*end == ' ') {
                last_space = end;
            }
            end++;
            while (((unsigned char)*end & 0xc0) == 0x80) {
                end++;
            }
        }
        if (*end && *end != '\n' && last_space && last_space != start) {
            end = last_space;
        }
        if (renderer && y - scroll + height >= 62 && y - scroll < 414) {
            char *line = strndup(start, (size_t)(end - start));
            if (line) {
                text(renderer, font, line, color, 24, y - scroll);
                free(line);
            }
        }
        y += height;
        start = end + (*end == ' ' || *end == '\n');
    }
    return y;
}

static int rows(SDL_Renderer *renderer, TTF_Font *font, const struct Snapshot *snapshot,
                struct Navigation *state)
{
    int y = 70;
    int found = 0;
    for (size_t i = 0; i < snapshot->count; i++) {
        const struct Reading *row = &snapshot->rows[i];
        if (row->category == state->category) {
            y = wrapped(renderer, font, row->label, accent, y, state->scroll);
            y = wrapped(renderer, font, reading_value(row), text_color, y, state->scroll) + 10;
            found = 1;
        }
    }
    if (!found) {
        y = wrapped(renderer, font, "Unavailable", text_color, y, state->scroll);
    }
    return y;
}

void view_render(SDL_Renderer *renderer, TTF_Font *font, const struct Snapshot *snapshot,
                 struct Navigation *state)
{
    clear(renderer);
    text(renderer, font, category_name(state->category), accent, 24, 18);
    int bottom = rows(NULL, font, snapshot, state);
    state->scroll = SDL_min(state->scroll, SDL_max(0, bottom - 410));
    SDL_Rect viewport = {0, 62, 640, 352};
    SDL_RenderSetClipRect(renderer, &viewport);
    rows(renderer, font, snapshot, state);
    SDL_RenderSetClipRect(renderer, NULL);
    const char *save_status = state->report_status[0] ? state->report_status : "X / F2 Save TXT";
    text(renderer, font, save_status, accent, 24, 419);
    text(renderer, font, "← → Category   ↑ ↓ Scroll   B / Esc Exit", text_color, 24, 448);
    SDL_RenderPresent(renderer);
}
