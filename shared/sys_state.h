#pragma once

#include <stdbool.h>
#include <sys/cdefs.h>

// https://github.com/OSM-Made/Orbis-Suite/blob/67be2f38902df5010144f17f35d1a823ebb4238f/Playstation/OrbisAPIDaemon/SystemMonitor.cpp#L9
// https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/blob/0a1aaf9dd4a92695538bdeb09fb056d06dd11725/include/orbis/_types/sys_service.h#L108
enum
{
    SYS_STATE_INVALID = 0,
    SYS_STATE_INITIALIZING = 10,
    SYS_STATE_SHUTDOWN_ON_GOING = 100,
    SYS_STATE_POWER_SAVING = 200,
    SYS_STATE_SUSPEND_ON_GOING = 300,
    SYS_STATE_MAIN_ON_STANDBY = 500,
    SYS_STATE_WORKING = 1000,
};

__BEGIN_DECLS
bool isPatchAllowed_(const char* user);
/**
 * sceSystemStateMgrGetCurrentState() without a notification.
 **/
int sys_state_current(void);
const char* sys_state_name(const int state);
/**
 * False while the console is initializing, shutting down or going to / in rest mode.
 **/
bool sys_state_allows_patch(const int state);
__END_DECLS

#define isPatchAllowed() isPatchAllowed_(FILE_FUNC_LINE)
