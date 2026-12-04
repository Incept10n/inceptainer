#ifndef CONFIG_H
#define CONFIG_H

typedef struct {
    char *command;
} container_config_t;

int config_load(const char *path, container_config_t *config);

void config_free(container_config_t *config);

#endif