#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <sched.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>

#include "container.h"

#define STACK_SIZE (1024 * 1024)

static int child_fn(void *arg) {
    const container_config_t *config = (const container_config_t *)arg;

    if (sethostname("my-container", 12) == -1) {
        perror("sethostname");
        return 1;
    }

    printf("[child] hostname set to 'my-container', PID inside ns = %d\n", getpid());
    fflush(stdout);

    execl(config->command, "my-container", (char *)NULL);
    //execl(config->command, config->command, (char *)NULL);

    perror("execl");
    return 1;
}

int container_run(const container_config_t *config) {
    printf("[parent] launching command: %s\n", config->command);
    printf("[parent] hostname before clone: ");
    fflush(stdout);
    system("hostname");

    char *stack = malloc(STACK_SIZE);
    if (!stack) {
        perror("malloc");
        return -1;
    }

    pid_t pid = clone(child_fn, stack + STACK_SIZE,
                      CLONE_NEWUTS | CLONE_NEWPID | CLONE_NEWNS | SIGCHLD,
                      (void *)config);
    if (pid == -1) {
        perror("clone");
        free(stack);
        return -1;
    }

    printf("[parent] child created with host PID = %d\n", pid);
    fflush(stdout);

    int status = 0;
    if (waitpid(pid, &status, 0) == -1) {
        perror("waitpid");
        free(stack);
        return -1;
    }

    printf("[parent] child exited. hostname after: ");
    fflush(stdout);
    system("hostname");

    free(stack);

    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    return -1;
}