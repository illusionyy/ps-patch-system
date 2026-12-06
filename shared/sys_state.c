#include "sys_state.h"
#include "notify.h"
#include <stdio.h>

int sceSystemStateMgrGetCurrentState(void);

int sys_state_current(void)
{
    return sceSystemStateMgrGetCurrentState();
}

const char* sys_state_name(const int state)
{
    switch (state)
    {
        case SYS_STATE_INVALID:
        {
            return "INVALID_STATE";
        }
        case SYS_STATE_INITIALIZING:
        {
            return "INITIALIZING";
        }
        case SYS_STATE_SHUTDOWN_ON_GOING:
        {
            return "SHUTDOWN_ON_GOING";
        }
        case SYS_STATE_POWER_SAVING:
        {
            return "POWER_SAVING";
        }
        case SYS_STATE_SUSPEND_ON_GOING:
        {
            return "SUSPEND_ON_GOING";
        }
        case SYS_STATE_MAIN_ON_STANDBY:
        {
            return "MAIN_ON_STANDBY";
        }
        case SYS_STATE_WORKING:
        {
            return "WORKING";
        }
        default:
        {
            break;
        }
    }
    return "UNKNOWN";
}

bool sys_state_allows_patch(const int state)
{
    switch (state)
    {
        case SYS_STATE_INITIALIZING:
        case SYS_STATE_SHUTDOWN_ON_GOING:
        case SYS_STATE_POWER_SAVING:
        case SYS_STATE_SUSPEND_ON_GOING:
        case SYS_STATE_MAIN_ON_STANDBY:
        {
            return false;
        }
        default:
        {
            break;
        }
    }
    return true;
}

bool isPatchAllowed_(const char* user)
{
    const int r = sys_state_current();
    notify_(false, user, "sceSystemStateMgrGetCurrentState() %d 0x%08x\n", r, r);
    return sys_state_allows_patch(r);
}
