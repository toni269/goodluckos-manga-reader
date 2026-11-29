#include "i18n.h"

#include <string.h>

static bool spanish;

static const struct {
    const char *english;
    const char *spanish;
} messages[] = {
    {"Manga Reader", "Lector de manga"},
    {"Loading page…", "Cargando página…"},
    {"Chapter finished", "Capítulo terminado"},
    {"A / →  Next Chapter", "A / →  Siguiente capítulo"},
    {"A / ←  Next Chapter", "A / ←  Siguiente capítulo"},
    {"B / ←  Back to last page", "B / ←  Volver a la última página"},
    {"B / →  Back to last page", "B / →  Volver a la última página"},
    {"Manga Library", "Biblioteca de manga"},
    {"Copy CBZ chapters to HOME/manga/.", "Copia capítulos CBZ a HOME/manga/."},
    {"Continue Reading", "Continuar leyendo"},
    {"%s%sPage %zu of %zu", "%s%sPágina %zu de %zu"},
    {"A  Open     X  Direction     B  Back", "A  Abrir     X  Dirección     B  Volver"},
    {"START  Español", "START  English"},
    {"Check saved reading progress.", "Revisa el progreso guardado."},
    {"Direction: right to left", "Dirección: de derecha a izquierda"},
    {"Direction: left to right", "Dirección: de izquierda a derecha"},
    {"Cannot display page. Press B to go back.",
     "No se puede mostrar la página. Pulsa B para volver."},
    {"Cannot open this CBZ. Choose another chapter.",
     "No se puede abrir el CBZ. Elige otro capítulo."},
    {"Cannot scan HOME/manga/.", "No se puede leer HOME/manga/."},
    {"A  View   L1/R1  Page   B  Back   Y  Hide",
     "A  Vista   L1/R1  Página   B  Volver   Y  Ocultar"},
    {"Up/Down  Scroll   Left/Right  Turn", "Arriba/Abajo  Desplazar   Izq./Der.  Página"},
    {"Down  Fit width   Left/Right  Turn", "Abajo  Ajustar al ancho   Izq./Der.  Pasar página"},
    {"Finished", "Terminado"},
    {"In progress", "En lectura"},
    {"Unread", "Sin leer"},
    {"Chapter %s  ·  %s", "Capítulo %s  ·  %s"},
};

void manga_language_set(bool enabled) { spanish = enabled; }

bool manga_language_spanish(void) { return spanish; }

bool manga_language_is_spanish(const char *locale)
{
    return locale && strncmp(locale, "es", 2) == 0 && strchr("_-.@", locale[2]) != NULL;
}

const char *manga_translate(const char *message)
{
    if (spanish && message) {
        for (size_t i = 0; i < sizeof messages / sizeof messages[0]; i++) {
            if (strcmp(messages[i].english, message) == 0)
                return messages[i].spanish;
        }
    }
    return message;
}
