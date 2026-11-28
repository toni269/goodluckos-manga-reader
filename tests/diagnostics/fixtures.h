#ifndef DIAGNOSTICS_FIXTURES_H
#define DIAGNOSTICS_FIXTURES_H

#include "diagnostics/probe.h"

struct FixtureFile {
    const char *path;
    const char *content;
};

struct Probe fixture_probe(const struct FixtureFile *files);

#endif
