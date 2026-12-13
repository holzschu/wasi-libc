#include <errno.h>
#include <spawn.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>

enum {
	ASHELL_SPAWN_SEARCH_PATH = 1,
	ASHELL_WAIT_NOHANG = 1,
	ASHELL_PROCESS_MAX_VECTOR = 4096,
};

/* The ashell_v1 ABI uses wasm32 byte addresses and lengths, and returns
 * negative WASI Preview 1 errno values. The host copies slices on the call. */
struct process_slice {
	uint32_t offset;
	uint32_t length;
};

_Static_assert(sizeof(struct process_slice) == 8, "Invalid ashell_v1 slice layout");

__attribute__((import_module("ashell_v1"), import_name("process_spawn")))
extern int32_t __ashell_process_spawn(const char *path, uint32_t path_length,
	const struct process_slice *argv, uint32_t argc, const struct process_slice *env,
	uint32_t envc, const void *actions, uint32_t action_count, uint32_t flags, int32_t *child);

__attribute__((import_module("ashell_v1"), import_name("process_wait")))
extern int32_t __ashell_process_wait(int32_t child, uint32_t flags, int32_t *status);

static int pack_vector(char *const vector[], struct process_slice **slices, uint32_t *length)
{
	uint32_t count = 0;
	if (vector) {
		while (vector[count]) {
			if (count == ASHELL_PROCESS_MAX_VECTOR) return E2BIG;
			count++;
		}
	}

	*length = count;
	if (!count) return 0;

	struct process_slice *packed = malloc(count * sizeof(*packed));
	if (!packed) return ENOMEM;
	for (uint32_t i = 0; i < count; i++) {
		packed[i] = (struct process_slice){(uintptr_t)vector[i], strlen(vector[i])};
	}
	*slices = packed;
	return 0;
}

static int spawn_child(pid_t *child, const char *path,
	const posix_spawn_file_actions_t *actions, const posix_spawnattr_t *attributes,
	char *const argv[], char *const envp[], uint32_t flags)
{
	if (!path || !argv || !argv[0]) return EINVAL;
	if (actions || attributes) return ENOTSUP;

	struct process_slice *args = NULL, *env = NULL;
	uint32_t argc, envc;
	int saved_errno = errno;
	int error = pack_vector(argv, &args, &argc);
	if (!error) error = pack_vector(envp, &env, &envc);
	if (!error) {
		int32_t pid;
		error = -__ashell_process_spawn(path, strlen(path), args, argc,
			env, envc, NULL, 0, flags, &pid);
		if (!error && child) *child = pid;
	}
	free(env);
	free(args);
	errno = saved_errno;
	return error;
}

int posix_spawn(pid_t *child, const char *path,
	const posix_spawn_file_actions_t *actions, const posix_spawnattr_t *attributes,
	char *const argv[], char *const envp[])
{
	return spawn_child(child, path, actions, attributes, argv, envp, 0);
}

int posix_spawnp(pid_t *child, const char *file,
	const posix_spawn_file_actions_t *actions, const posix_spawnattr_t *attributes,
	char *const argv[], char *const envp[])
{
	return spawn_child(child, file, actions, attributes, argv, envp, ASHELL_SPAWN_SEARCH_PATH);
}

pid_t waitpid(pid_t child, int *status, int options)
{
	if (options & ~WNOHANG) {
		errno = EINVAL;
		return -1;
	}

	int32_t encoded;
	int32_t result = __ashell_process_wait(child, options & WNOHANG ? ASHELL_WAIT_NOHANG : 0,
		&encoded);
	if (result < 0) {
		errno = -result;
		return -1;
	}
	if (result > 0 && status) *status = encoded;
	return result;
}

pid_t wait(int *status)
{
	return waitpid(-1, status, 0);
}
