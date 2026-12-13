#ifndef _SPAWN_H
#define _SPAWN_H

#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct __posix_spawn_file_actions posix_spawn_file_actions_t;
typedef struct __posix_spawnattr posix_spawnattr_t;

/* a-Shell worker spawn. File actions and attributes must both be NULL.
 * argv[0] must match the path (or file), and posix_spawn requires a slash.
 * Returns an error number on failure, leaving the child output unchanged. */
int posix_spawn(pid_t *, const char *, const posix_spawn_file_actions_t *,
	const posix_spawnattr_t *, char *const [], char *const []);
int posix_spawnp(pid_t *, const char *, const posix_spawn_file_actions_t *,
	const posix_spawnattr_t *, char *const [], char *const []);

#ifdef __cplusplus
}
#endif

#endif
