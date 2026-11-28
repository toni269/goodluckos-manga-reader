#ifndef DIAGNOSTICS_VIEW_H
#define DIAGNOSTICS_VIEW_H

#include "report.h"

#include <SDL.h>
#include <SDL_ttf.h>

struct Navigation {
    enum Category category;
    int scroll;
    int stick_direction[SDL_CONTROLLER_AXIS_MAX];
    Uint32 stick_repeat_at[SDL_CONTROLLER_AXIS_MAX];
    char report_status[REPORT_NAME_SIZE + 12];
};

int view_save_requested(const SDL_Event *event);
void view_repeat(struct Navigation *state, Uint32 now);
int view_input(struct Navigation *state, const SDL_Event *event);
void view_splash(SDL_Renderer *renderer, TTF_Font *font);
void view_render(SDL_Renderer *renderer, TTF_Font *font, const struct Snapshot *snapshot,
                 struct Navigation *state);

#endif
