#ifndef _SYS_WAIT_H
#define _SYS_WAIT_H

#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Wait for an a-Shell worker. waitpid supports a positive PID or -1,
 * and only WNOHANG. The status is written only when a worker is reaped. */
pid_t wait(int *);
pid_t waitpid(pid_t, int *, int);

#define WNOHANG 1
#define WEXITSTATUS(s) (((s) & 0xff00) >> 8)
#define WTERMSIG(s) ((s) & 0x7f)
#define WIFEXITED(s) (!WTERMSIG(s))
#define WIFSIGNALED(s) (((s)&0xffff)-1U < 0xffu)

#ifdef __cplusplus
}
#endif

#endif
