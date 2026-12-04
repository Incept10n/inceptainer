#include <stdio.h>
#include "config.h"
#include "container.h"

int main(void) {
    container_config_t config = {0};

    if (config_load("inceptainerFile.yaml", &config) != 0) {
        fprintf(stderr, "Key 'command' not found or file unreadable\n");
        return 1;
    }

    int rc = container_run(&config);

    config_free(&config);

    return rc == 0 ? 0 : 1;
}