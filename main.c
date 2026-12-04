#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <yaml.h>
#include <sched.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>

#define STACK_SIZE (1024 * 1024)

static int child_fn(void *arg) {
    char *command = (char *)arg;

    if (sethostname("my-container", 12) == -1) {
        perror("sethostname");
        return 1;
    }

    printf("[child] hostname set to 'my-container', PID inside ns = %d\n", getpid());
    fflush(stdout);

    execl(command, "my-container", (char *)NULL);

    perror("execl");
    return 1;
}


static char *read_command_from_yaml(const char *path)
{
    FILE *fh = fopen(path, "rb");

    if (!fh)
    {
        perror("path");
        return NULL;
    }

    yaml_parser_t parser;

    if (!yaml_parser_initialize(&parser))
    {
        fprintf(stderr, "Failed to initialize YAML parser\n");
        fclose(fh);
        return NULL;
    }

    yaml_parser_set_input_file(&parser, fh);
    yaml_event_t event;
    int done = 0;
    char *last_key = NULL;
    char *command = NULL;

    while (!done)
    {
        if (!yaml_parser_parse(&parser, &event))
        {
            fprintf(stderr, "YAML parse error: %s\n", parser.problem);
            break;
        }

        if (event.type == YAML_SCALAR_EVENT)
        {
            char *value = (char *)event.data.scalar.value;

            if (last_key != NULL)
            {
                if (strcmp(last_key, "command") == 0 && command == NULL)
                {
                    command = strdup(value);
                }
                free(last_key);
                last_key = NULL;
            }
            else
            {
                last_key = strdup(value);
            }
        }

        done = (event.type == YAML_STREAM_END_EVENT);
        yaml_event_delete(&event);
    }

    if (last_key)
        free(last_key);
    yaml_parser_delete(&parser);
    fclose(fh);

    return command;
}

int main(void)
{
    char *command = read_command_from_yaml("inceptainerFile.yaml");
    if (!command) {
        fprintf(stderr, "Key 'command' not found or file unreadable\n");
        return 1;
    }

    printf("[parent] launching command: %s\n", command);
    printf("[parent] hostname before clone: ");
    fflush(stdout);
    system("hostname");

    char *stack = malloc(STACK_SIZE);

    if (!stack) {
        perror("malloc");
        free(command);
        return 1;
    }

    pid_t pid = clone(child_fn, stack + STACK_SIZE,
                      CLONE_NEWUTS | CLONE_NEWPID | CLONE_NEWNS | SIGCHLD,
                      command);
    
    if (pid == -1) {
        perror("clone");
        free(stack);
        free(command);
        return 1;
    }

    printf("[parent] child created with host PID = %d\n", pid);
    fflush(stdout);

    if (waitpid(pid, NULL, 0) == -1) {
        perror("waitpid");
    }

    printf("[parent] child exited. hostname after: ");
    fflush(stdout);
    system("hostname");

    free(stack);
    free(command);
    return 0;
}