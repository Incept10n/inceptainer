#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <yaml.h>

#include "config.h"

static char *read_command_from_yaml(const char *path) {
    FILE *fh = fopen(path, "rb");
    if (!fh) {
        perror(path);
        return NULL;
    }

    yaml_parser_t parser;
    if (!yaml_parser_initialize(&parser)) {
        fprintf(stderr, "Failed to initialize YAML parser\n");
        fclose(fh);
        return NULL;
    }
    yaml_parser_set_input_file(&parser, fh);

    yaml_event_t event;
    int done = 0;
    char *last_key = NULL;
    char *command = NULL;

    while (!done) {
        if (!yaml_parser_parse(&parser, &event)) {
            fprintf(stderr, "YAML parse error: %s\n", parser.problem);
            break;
        }

        if (event.type == YAML_SCALAR_EVENT) {
            char *value = (char *)event.data.scalar.value;

            if (last_key != NULL) {
                if (strcmp(last_key, "command") == 0 && command == NULL) {
                    command = strdup(value);
                }
                free(last_key);
                last_key = NULL;
            } else {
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

int config_load(const char *path, container_config_t *config) {
    memset(config, 0, sizeof(*config));

    config->command = read_command_from_yaml(path);
    if (!config->command) {
        return -1;
    }
    return 0;
}

void config_free(container_config_t *config) {
    if (!config) return;
    free(config->command);
    config->command = NULL;
}