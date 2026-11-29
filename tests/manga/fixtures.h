#ifndef MANGA_FIXTURES_H
#define MANGA_FIXTURES_H

void fixture_home(char *path);
void fixture_cbz(const char *path, const char *metadata, int broken);

void fixture_corrupt_cbz(const char *path, const char *metadata);

#endif
