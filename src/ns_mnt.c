#define _GNU_SOURCE
#include <stdio.h>
#include <unistd.h>
#include <sys/mount.h>
#include <sys/syscall.h>

#include "ns_mnt.h"

static int mount_at(const char *rootfs, const char *dir, const char *src,
                    const char *fstype, unsigned long flags) {
    char path[512];

    snprintf(path, sizeof(path), "%s/%s", rootfs, dir);
    if (mount(src, path, fstype, flags, NULL) == -1) {
        perror(path);
        return -1;
    }
    return 0;
}

int ns_mnt_setup(const char *rootfs) {
    if (mount(NULL, "/", NULL, MS_REC | MS_PRIVATE, NULL) == -1) {
        perror("make-rprivate /");
        return -1;
    }

    if (mount(rootfs, rootfs, NULL, MS_BIND, NULL) == -1) {
        perror("bind rootfs");
        return -1;
    }

    if (mount_at(rootfs, "proc", "proc", "proc", 0) == -1) return -1;
    if (mount_at(rootfs, "sys", "sysfs", "sysfs", 0) == -1) return -1;
    if (mount_at(rootfs, "dev", "/dev", NULL, MS_BIND | MS_REC) == -1) return -1;

    if (chdir(rootfs) == -1) {
        perror("chdir rootfs");
        return -1;
    }
    if (syscall(SYS_pivot_root, ".", "old") == -1) {
        perror("pivot_root");
        return -1;
    }
    if (umount2("/old", MNT_DETACH) == -1) {
        perror("umount old root");
        return -1;
    }
    if (chdir("/") == -1) {
        perror("chdir /");
        return -1;
    }
    return 0;
}
