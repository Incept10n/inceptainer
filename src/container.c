#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sched.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>

#include "container.h"
#include "rootfs.h"
#include "ns_uts.h"
#include "ns_mnt.h"

#define STACK_SIZE (1024 * 1024)

typedef struct {
    const container_config_t *config;
    const char *name;
    const char *rootfs;
} child_args_t;

static int child_fn(void *arg) {
    const child_args_t *args = (const child_args_t *)arg;

    if (ns_uts_setup(args->name) != 0) return 1;
    if (ns_mnt_setup(args->rootfs) != 0) return 1;

    printf("[child] hostname '%s', PID inside ns = %d\n", args->name, getpid());
    fflush(stdout);

    setenv("PATH", "/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin", 1);
    setenv("HOME", "/root", 1);

    int argc = args->config->argc;
    char **argv = calloc((size_t)argc + 2, sizeof(*argv));
    if (!argv) {
        perror("calloc");
        return 1;
    }
    argv[0] = args->config->command;
    for (int i = 0; i < argc; i++) {
        argv[i + 1] = args->config->args[i];
    }

    execv(args->config->command, argv);

    perror("execv");
    return 1;
}

int container_run(const container_config_t *config) {
    const char *name = config->name ? config->name : "default";
    char rootfs[512];

    if (rootfs_prepare(name, config->base_layer, rootfs, sizeof(rootfs)) != 0) {
        return -1;
    }

    printf("[parent] rootfs: %s\n", rootfs);
    printf("[parent] launching command: %s\n", config->command);

    char *stack = malloc(STACK_SIZE);
    if (!stack) {
        perror("malloc");
        return -1;
    }

    child_args_t args = { config, name, rootfs };
    pid_t pid = clone(child_fn, stack + STACK_SIZE,
                      CLONE_NEWUTS | CLONE_NEWPID | CLONE_NEWNS | SIGCHLD,
                      &args);
    if (pid == -1) {
        perror("clone");
        free(stack);
        rootfs_cleanup(rootfs);
        return -1;
    }

    printf("[parent] child host PID: %d\n", pid);
    fflush(stdout);

    int status = 0;
    if (waitpid(pid, &status, 0) == -1) {
        perror("waitpid");
        free(stack);
        return -1;
    }

    free(stack);
    rootfs_cleanup(rootfs);

    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    return -1;
}
