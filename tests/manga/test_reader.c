#include "manga/i18n.h"
#include "manga/reader.h"
#include <string.h>

#include <assert.h>

int main(void)
{
    assert(manga_key(SDLK_F1) == MANGA_LEGEND);
    assert(manga_button(SDL_CONTROLLER_BUTTON_Y) == MANGA_LEGEND);
    assert(manga_key(SDLK_F2) == MANGA_LANGUAGE);
    assert(manga_button(SDL_CONTROLLER_BUTTON_START) == MANGA_LANGUAGE);
    assert(manga_language_is_spanish("es_ES.UTF-8"));
    assert(!manga_language_is_spanish("en_US.UTF-8"));
    manga_language_set(true);
    assert(strcmp(manga_translate("Chapter finished"), "Capítulo terminado") == 0);
    manga_language_set(false);
    assert(strcmp(manga_translate("Chapter finished"), "Chapter finished") == 0);
    assert(manga_scroll_position(0, 160, 0) == 0);
    int middle = manga_scroll_position(0, 160, 160);
    assert(middle > 0 && middle < 160);
    assert(manga_scroll_position(0, 160, 300) == 160);
    assert(manga_scroll_position(160, 0, 80) > 0);
    assert(manga_scroll_position(160, 0, 300) == 0);
    MangaReader reader = {.pages = 3};
    assert(manga_key(SDLK_RETURN) == MANGA_CONFIRM);
    assert(manga_key(SDLK_ESCAPE) == MANGA_BACK);
    assert(manga_button(SDL_CONTROLLER_BUTTON_A) == MANGA_CONFIRM);
    assert(manga_button(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) == MANGA_NEXT);
    SDL_Rect area = manga_reader_viewport(&reader, 800, 1800);
    assert(area.h == 480 && area.w < 640 && area.x > 0);
    manga_reader_action(&reader, MANGA_DOWN, 800, 1800, 100);
    assert(reader.fit);
    area = manga_reader_viewport(&reader, 800, 1800);
    assert(area.w == 640 && area.y == 0);
    manga_reader_action(&reader, MANGA_DOWN, 800, 1800, 100);
    assert(reader.scroll == 128);
    for (int i = 0; i < 7; i++)
        manga_reader_action(&reader, MANGA_DOWN, 800, 1800, 100);
    area = manga_reader_viewport(&reader, 800, 1800);
    assert(area.y + area.h == 480);
    manga_reader_action(&reader, MANGA_NEXT, 800, 1800, 100);
    assert(reader.page == 1 && reader.scroll == 0);
    manga_reader_action(&reader, MANGA_RIGHT, 800, 1800, 100);
    assert(reader.fit && reader.page == 0 && reader.scroll == 0);
    manga_reader_action(&reader, MANGA_LEFT, 800, 1800, 100);
    assert(reader.fit && reader.page == 1 && reader.scroll == 0);
    assert(reader.counter_until > 100);
    manga_reader_action(&reader, MANGA_CONFIRM, 800, 1800, 100);
    manga_reader_action(&reader, MANGA_LEFT, 800, 1800, 100);
    assert(reader.page == 2);
    assert(manga_page_direction(&reader, MANGA_LEFT) == MANGA_NEXT);
    assert(manga_page_direction(&reader, MANGA_RIGHT) == MANGA_PREVIOUS);
    reader.left_to_right = true;
    assert(manga_page_direction(&reader, MANGA_RIGHT) == MANGA_NEXT);
    assert(manga_page_direction(&reader, MANGA_LEFT) == MANGA_PREVIOUS);
    manga_reader_action(&reader, MANGA_LEFT, 800, 1800, 100);
    assert(reader.page == 1);
    assert(manga_reader_action(&reader, MANGA_BACK, 800, 1800, 100) == MANGA_RETURN);
}
