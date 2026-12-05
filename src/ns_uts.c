#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "ns_uts.h"

int ns_uts_setup(const char *hostname) {
    if (sethostname(hostname, strlen(hostname)) == -1) {
        perror("sethostname");
        return -1;
    }
    return 0;
}
