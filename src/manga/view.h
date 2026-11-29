#ifndef MANGA_VIEW_H
#define MANGA_VIEW_H
#include "library.h"
#include <SDL_ttf.h>

const char *manga_view_status(MangaPosition progress);
void manga_view_chapter_label(const MangaChapter *chapter, char *label, size_t size);

void manga_view_clear(SDL_Renderer *renderer);
void manga_view_text(SDL_Renderer *renderer, TTF_Font *font, const char *text, int x, int y,
                     int width);
void manga_view_highlight(SDL_Renderer *renderer, int y, int width, int height);
void manga_view_splash(SDL_Renderer *renderer, TTF_Font *font, SDL_Texture *icon);
#endif
