#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <yaml.h>

#include "config.h"

static void set_field(container_config_t *config, const char *key,
                      const char *value) {
    if (strcmp(key, "command") == 0) {
        free(config->command);
        config->command = strdup(value);
    } else if (strcmp(key, "base-layer") == 0) {
        free(config->base_layer);
        config->base_layer = strdup(value);
    }
}

static void add_arg(container_config_t *config, const char *value) {
    char **args = realloc(config->args,
                          (size_t)(config->argc + 1) * sizeof(*args));
    if (!args) {
        return;
    }
    config->args = args;

    config->args[config->argc] = strdup(value);
    if (config->args[config->argc]) {
        config->argc++;
    }
}

static int read_config_from_yaml(const char *path, container_config_t *config) {
    FILE *fh = fopen(path, "rb");
    if (!fh) {
        perror(path);
        return -1;
    }

    yaml_parser_t parser;
    if (!yaml_parser_initialize(&parser)) {
        fprintf(stderr, "Failed to initialize YAML parser\n");
        fclose(fh);
        return -1;
    }
    yaml_parser_set_input_file(&parser, fh);

    yaml_event_t event;
    int done = 0;
    int depth = 0;
    int collecting_args = 0;
    char *key = NULL;

    while (!done) {
        if (!yaml_parser_parse(&parser, &event)) {
            fprintf(stderr, "YAML parse error: %s\n", parser.problem);
            break;
        }

        switch (event.type) {
        case YAML_MAPPING_START_EVENT:
            depth++;
            break;
        case YAML_MAPPING_END_EVENT:
            depth--;
            break;
        case YAML_SEQUENCE_START_EVENT:
            if (key && strcmp(key, "args") == 0) {
                collecting_args = 1;
                free(key);
                key = NULL;
            }
            break;
        case YAML_SEQUENCE_END_EVENT:
            collecting_args = 0;
            break;
        case YAML_SCALAR_EVENT: {
            char *value = (char *)event.data.scalar.value;

            if (collecting_args) {
                add_arg(config, value);
            } else if (depth == 1 && config->name == NULL) {
                config->name = strdup(value);
            } else if (depth == 2) {
                if (key == NULL) {
                    key = strdup(value);
                } else {
                    set_field(config, key, value);
                    free(key);
                    key = NULL;
                }
            }
            break;
        }
        default:
            break;
        }

        done = (event.type == YAML_STREAM_END_EVENT);
        yaml_event_delete(&event);
    }

    free(key);
    yaml_parser_delete(&parser);
    fclose(fh);

    return config->command ? 0 : -1;
}

int config_load(const char *path, container_config_t *config) {
    memset(config, 0, sizeof(*config));
    return read_config_from_yaml(path, config);
}

void config_free(container_config_t *config) {
    if (!config) return;

    for (int i = 0; i < config->argc; i++) {
        free(config->args[i]);
    }
    free(config->args);
    free(config->name);
    free(config->base_layer);
    free(config->command);

    config->args = NULL;
    config->argc = 0;
    config->name = NULL;
    config->base_layer = NULL;
    config->command = NULL;
}
