#ifndef DIAGNOSTICS_REPORT_H
#define DIAGNOSTICS_REPORT_H

#include "snapshot.h"

enum { REPORT_NAME_SIZE = 48 };

int report_save(const struct Snapshot *snapshot, const char *directory,
                char name[static REPORT_NAME_SIZE]);

#endif
