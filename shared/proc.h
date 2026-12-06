#pragma once

#include <stdbool.h>
#include <sys/cdefs.h>
#include <unistd.h>

#define PROC_BUFF_N 32

__BEGIN_DECLS
/**
 * Retrieves thread name of given pid, max size for buf is 32 bytes,
 * any larger buf will be truncated to 31 characters + null term.
 **/
int sys_thr_get_name(const int pid, char buf[PROC_BUFF_N]);
/**
 * Find the pid of a process with the given name. If multiple processes share
 * the same name, the one with the lowest pid is returned.
 **/
pid_t findpid(const char* procname);
void kill_last_pid(const char* procname);
/**
 * Returns 1 if the process is stopped by a signal (SIGSTOP), 0 if it is not
 * (running, exiting, traced), or -1 if it does not exist or its state can't be read.
 **/
int proc_is_stopped(const pid_t pid);
/**
 * True only if the process no longer exists (kill(pid, 0) fails with ESRCH).
 * Use it to tell an exited process from a state that can't be read.
 **/
bool proc_gone(const pid_t pid);
__END_DECLS
