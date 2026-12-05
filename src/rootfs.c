#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "rootfs.h"

#define BASE_DIR  "/opt/inceptainer"
#define LAYER_DIR BASE_DIR "/layers"

/* Fixed Alpine minirootfs; override with INCEPTAINER_LAYER_URL. */
#define DEFAULT_LAYER_URL \
    "https://dl-cdn.alpinelinux.org/alpine/latest-stable/releases/x86_64/alpine-minirootfs-3.25.0-x86_64.tar.gz"

static int run(char *const argv[]) {
    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        return -1;
    }
    if (pid == 0) {
        execvp(argv[0], argv);
        perror(argv[0]);
        _exit(127);
    }

    int status = 0;
    if (waitpid(pid, &status, 0) == -1) {
        perror("waitpid");
        return -1;
    }
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        return -1;
    }
    return 0;
}

static int ensure_dir(const char *path) {
    if (mkdir(path, 0755) == -1 && errno != EEXIST) {
        perror(path);
        return -1;
    }
    return 0;
}

static int valid_name(const char *name) {
    if (!name || !*name) return 0;
    if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) return 0;
    if (strchr(name, '/')) return 0;
    return 1;
}

static int ensure_layer(const char *layer, char *path, size_t pathsz) {
    snprintf(path, pathsz, "%s/%s.tgz", LAYER_DIR, layer);
    if (access(path, F_OK) == 0) {
        return 0;
    }

    const char *url = getenv("INCEPTAINER_LAYER_URL");
    if (!url || !*url) {
        url = DEFAULT_LAYER_URL;
    }

    fprintf(stderr, "[rootfs] downloading %s -> %s\n", url, path);
    char *argv[] = { "curl", "-fsSL", "-o", path, (char *)url, NULL };
    if (run(argv) != 0) {
        fprintf(stderr, "[rootfs] download failed\n");
        return -1;
    }
    return 0;
}

static int make_mountpoints(const char *rootfs) {
    const char *dirs[] = { "proc", "sys", "dev", "tmp", "old" };
    char path[512];

    for (size_t i = 0; i < sizeof(dirs) / sizeof(dirs[0]); i++) {
        snprintf(path, sizeof(path), "%s/%s", rootfs, dirs[i]);
        if (ensure_dir(path) != 0) {
            return -1;
        }
    }
    return 0;
}

int rootfs_prepare(const char *name, const char *base_layer, char *out,
                   size_t outsz) {
    if (!valid_name(name)) {
        fprintf(stderr, "[rootfs] invalid container name\n");
        return -1;
    }
    if (!base_layer || !*base_layer) {
        base_layer = "alpine";
    }
    if (!valid_name(base_layer)) {
        fprintf(stderr, "[rootfs] invalid base layer\n");
        return -1;
    }

    if (ensure_dir(BASE_DIR) != 0) return -1;
    if (ensure_dir(LAYER_DIR) != 0) return -1;

    snprintf(out, outsz, "%s/%s", BASE_DIR, name);
    if (ensure_dir(out) != 0) return -1;

    char sh[512];
    snprintf(sh, sizeof(sh), "%s/bin/sh", out);
    if (access(sh, F_OK) != 0) {
        char layer[512];
        if (ensure_layer(base_layer, layer, sizeof(layer)) != 0) {
            return -1;
        }
        fprintf(stderr, "[rootfs] extracting %s -> %s\n", layer, out);
        char *argv[] = { "tar", "-xzf", layer, "-C", out, NULL };
        if (run(argv) != 0) {
            fprintf(stderr, "[rootfs] extraction failed\n");
            return -1;
        }
    }

    return make_mountpoints(out);
}
