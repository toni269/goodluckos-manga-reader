#ifndef MANGA_READER_H
#define MANGA_READER_H
#include <SDL.h>
#include <stdbool.h>

enum { MANGA_WIDTH = 640, MANGA_HEIGHT = 480, MANGA_SCROLL_MS = 300 };

typedef enum {
    MANGA_NONE,
    MANGA_UP,
    MANGA_DOWN,
    MANGA_LEFT,
    MANGA_RIGHT,
    MANGA_CONFIRM,
    MANGA_BACK,
    MANGA_PREVIOUS,
    MANGA_NEXT,
    MANGA_SETTINGS,
    MANGA_LEGEND,
    MANGA_LANGUAGE
} MangaAction;

typedef enum { MANGA_STAY, MANGA_TURN, MANGA_RETURN, MANGA_FINISH } MangaResult;

typedef struct {
    size_t page;
    size_t pages;
    bool fit;
    bool left_to_right;
    int scroll;
    Uint64 counter_until;
} MangaReader;

MangaAction manga_page_direction(const MangaReader *reader, MangaAction action);
MangaAction manga_key(SDL_Keycode key);
MangaAction manga_button(Uint8 button);
SDL_Rect manga_reader_viewport(const MangaReader *reader, int width, int height);
int manga_scroll_position(int from, int target, Uint64 elapsed);
int manga_reader_scroll_limit(const MangaReader *reader, int width, int height);
MangaResult manga_reader_action(MangaReader *reader, MangaAction action, int width, int height,
                                Uint64 now);
#endif
