#include "view.h"
#include "i18n.h"

void manga_view_clear(SDL_Renderer *renderer)
{
    SDL_SetRenderDrawColor(renderer, 21, 25, 29, 255);
    SDL_RenderClear(renderer);
}

void manga_view_text(SDL_Renderer *renderer, TTF_Font *font, const char *text, int x, int y,
                     int width)
{
    if (!text || !*text)
        return;
    SDL_Color ink = {238, 245, 242, 255};
    SDL_Surface *surface = TTF_RenderUTF8_Blended(font, text, ink);
    if (!surface)
        return;
    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    int shown = SDL_min(width, surface->w);
    SDL_Rect source = {0, 0, shown, surface->h};
    SDL_Rect target = {x, y, shown, surface->h};
    SDL_FreeSurface(surface);
    if (texture) {
        SDL_RenderCopy(renderer, texture, &source, &target);
        SDL_DestroyTexture(texture);
    }
}

void manga_view_highlight(SDL_Renderer *renderer, int y, int width, int height)
{
    SDL_Rect row = {18, y, width, height};
    SDL_SetRenderDrawColor(renderer, 41, 66, 60, 255);
    SDL_RenderFillRect(renderer, &row);
    row.w = 4;
    SDL_SetRenderDrawColor(renderer, 135, 215, 182, 255);
    SDL_RenderFillRect(renderer, &row);
}

void manga_view_splash(SDL_Renderer *renderer, TTF_Font *font, SDL_Texture *icon)
{
    manga_view_clear(renderer);
    SDL_Rect mark = {272, 161, 96, 96};
    if (icon)
        SDL_RenderCopy(renderer, icon, NULL, &mark);
    int width = 0;
    TTF_SizeUTF8(font, manga_translate("Manga Reader"), &width, NULL);
    manga_view_text(renderer, font, manga_translate("Manga Reader"), (640 - width) / 2, 267, width);
    SDL_RenderPresent(renderer);
}

const char *manga_view_status(MangaPosition progress)
{
    if (progress.completed)
        return manga_translate("Finished");
    return progress.page ? manga_translate("In progress") : manga_translate("Unread");
}

void manga_view_chapter_label(const MangaChapter *chapter, char *label, size_t size)
{
    if (chapter->number) {
        SDL_snprintf(label, size, manga_translate("Chapter %s  ·  %s"), chapter->number,
                     manga_chapter_title(chapter));
    } else {
        SDL_snprintf(label, size, "%s", manga_chapter_title(chapter));
    }
}
