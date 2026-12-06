#pragma once

#include <sys/cdefs.h>

#include "path.h"

#define EVLOG_PATH BACKUP_DATA_PATCH_PATH "/patch-server.log"

__BEGIN_DECLS
/**
 * Append a timestamped line to EVLOG_PATH (and print it).
 * The file is opened and closed on every call so lines survive rest mode and crashes.
 * The file is truncated once it grows past ~256 KB.
 **/
void evlog(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
__END_DECLS
