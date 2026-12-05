#ifndef CONFIG_H
#define CONFIG_H

typedef struct {
    char *name;
    char *base_layer;
    char *command;
    char **args;
    int argc;
} container_config_t;

int config_load(const char *path, container_config_t *config);

void config_free(container_config_t *config);

#endif
