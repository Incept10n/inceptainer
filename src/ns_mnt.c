#define _GNU_SOURCE
#include <stdio.h>
#include <unistd.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/sysmacros.h>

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

static int mknod_at(const char *rootfs, const char *name, mode_t mode,
                    unsigned int major, unsigned int minor) {
    char path[512];

    snprintf(path, sizeof(path), "%s/dev/%s", rootfs, name);
    if (mknod(path, mode, makedev(major, minor)) == -1) {
        perror(path);
        return -1;
    }
    return 0;
}

static int setup_dev(const char *rootfs) {
    if (mount_at(rootfs, "dev", "tmpfs", "tmpfs", MS_NOSUID) == -1) {
        return -1;
    }

    if (mknod_at(rootfs, "null",    S_IFCHR | 0666, 1, 3) == -1) return -1;
    if (mknod_at(rootfs, "zero",    S_IFCHR | 0666, 1, 5) == -1) return -1;
    if (mknod_at(rootfs, "full",    S_IFCHR | 0666, 1, 7) == -1) return -1;
    if (mknod_at(rootfs, "random",  S_IFCHR | 0666, 1, 8) == -1) return -1;
    if (mknod_at(rootfs, "urandom", S_IFCHR | 0666, 1, 9) == -1) return -1;
    if (mknod_at(rootfs, "tty",     S_IFCHR | 0666, 5, 0) == -1) return -1;
    if (mknod_at(rootfs, "ptmx",    S_IFCHR | 0666, 5, 2) == -1) return -1;
    if (mknod_at(rootfs, "console", S_IFCHR | 0600, 5, 1) == -1) return -1;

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
    if (setup_dev(rootfs) == -1) return -1;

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
