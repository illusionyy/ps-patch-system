#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <time.h>
#include <pthread.h>
#include <sys/stat.h>

#include "evlog.h"
#include "file.h"

#define EVLOG_MAX_SIZE (256 * 1024)

static pthread_mutex_t evlog_mtx = PTHREAD_MUTEX_INITIALIZER;

void evlog(const char* fmt, ...)
{
    char msg[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(msg, sizeof(msg), fmt, args);
    va_end(args);

    char stamp[32] = "";
    const time_t now = time(NULL);
    struct tm tm_now;
    if (localtime_r(&now, &tm_now))
    {
        strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", &tm_now);
    }

    printf("[evlog] %s %s\n", stamp, msg);

    pthread_mutex_lock(&evlog_mtx);
    static bool dir_made = false;
    if (!dir_made)
    {
        // retry on the next call if it failed
        dir_made = mkdirs(EVLOG_PATH) == SUCCESS;
    }
    struct stat st;
    const bool too_big = stat(EVLOG_PATH, &st) == 0 && st.st_size > EVLOG_MAX_SIZE;
    FILE* f = fopen(EVLOG_PATH, too_big ? "w" : "a");
    if (f)
    {
        fprintf(f, "%s %s\n", stamp, msg);
        fclose(f);
    }
    pthread_mutex_unlock(&evlog_mtx);
}
