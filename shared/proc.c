#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>

#include <sys/sysctl.h>
#include <sys/user.h>
#include <sys/syscall.h>
#include <sys/mman.h>

#include "macro.h"
#include "stringid.h"

#include "notify.h"

#include "proc.h"

int sys_thr_get_name(const int pid, char buf[PROC_BUFF_N])
{
    const int SYS_thr_get_name = 0x268;
    // note: cant use sizeof(buf), compiler will tell you sizeof(char*)!
    return syscall(SYS_thr_get_name, pid, buf, PROC_BUFF_N);
}

pid_t findpid(const char* procname)
{
    int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0};
    pid_t mypid = getpid();
    size_t buf_size;
    pid_t pid = -1;
    uint8_t* buf;

    if (sysctl(mib, _countof(mib), 0, &buf_size, 0, 0))
    {
        return -__LINE__;
    }

    if (!(buf = (uint8_t*)malloc(buf_size)))
    {
        return -__LINE__;
    }

    if (sysctl(mib, _countof(mib), buf, &buf_size, 0, 0))
    {
        free(buf);
        return -__LINE__;
    }

    const auto proc_sid = sid_len(procname, -1);
    for (uint8_t* ptr = buf; ptr < (buf + buf_size);)
    {
        struct kinfo_proc* ki = (struct kinfo_proc*)ptr;
        const pid_t ki_pid = ki->ki_pid;
        if (proc_sid == sid_len(ki->ki_comm, -1) && ki_pid != mypid && (pid == -1 || ki_pid < pid))
        {
            pid = ki_pid;
        }
        ptr = ptr + ki->ki_structsize;
    }

    free(buf);

    if (pid == -1)
    {
        errno = ESRCH;
    }

    return pid;
}

#if !defined(SSTOP)
#define SSTOP 4  // sys/proc.h, process debugging or suspension
#endif
// sys/proc.h p_flag bits, same on PS4 and PS5 kernels
#define PROC_P_TRACED 0x00800
#define PROC_P_WEXIT 0x02000
#define PROC_P_STOPPED_SIG 0x20000

int proc_is_stopped(const pid_t pid)
{
    int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PID, pid};
    size_t buf_size = 0;
    if (sysctl(mib, _countof(mib), 0, &buf_size, 0, 0) || buf_size < sizeof(struct kinfo_proc))
    {
        return -1;
    }
    uint8_t* buf = (uint8_t*)malloc(buf_size);
    if (!buf)
    {
        return -1;
    }
    int r = -1;
    if (sysctl(mib, _countof(mib), buf, &buf_size, 0, 0) == 0 && buf_size >= sizeof(struct kinfo_proc))
    {
        const struct kinfo_proc* ki = (const struct kinfo_proc*)buf;
        // SSTOP is also reported while a process exits (P_STOPPED_SINGLE)
        // or sits in a debugger, count only a SIGSTOP of a live, untraced process
        r = ki->ki_pid == pid && ki->ki_stat == SSTOP && (ki->ki_flag & PROC_P_STOPPED_SIG) &&
            !(ki->ki_flag & (PROC_P_WEXIT | PROC_P_TRACED));
    }
    free(buf);
    return r;
}

bool proc_gone(const pid_t pid)
{
    return kill(pid, 0) != 0 && errno == ESRCH;
}

void kill_last_pid(const char* procname)
{
    pid_t pid = 0;
    while ((pid = findpid(procname)) > 0)
    {
        const int kr = kill(pid, SIGKILL);
        if (kr)
        {
            ui_perror("kill", "not enough permissions?");
            return;
        }
        printf("killed %d for %s\n", pid, procname);
        size_t retry = 0;
        const size_t max_retry = 10;
        pid_t curr_pid;
        while ((curr_pid = findpid(procname)) == pid)
        {
            if (retry >= max_retry)
            {
                printf("gave up waiting for pid %d to exit\n", pid);
                return;
            }
            retry++;
            printf("%lu/%lu %s still active at %d\n", retry, max_retry, procname, curr_pid);
            sleep(1);
        }
        printf("pid now %d\n", curr_pid);
    }
}
