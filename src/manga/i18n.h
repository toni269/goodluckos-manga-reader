#ifndef MANGA_I18N_H
#define MANGA_I18N_H
#include <stdbool.h>

void manga_language_set(bool spanish);
bool manga_language_spanish(void);
bool manga_language_is_spanish(const char *locale);
const char *manga_translate(const char *message);
#endif
