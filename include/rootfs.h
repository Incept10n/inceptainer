#ifndef ROOTFS_H
#define ROOTFS_H

#include <stddef.h>

int rootfs_prepare(const char *name, const char *base_layer, char *out,
                   size_t outsz);

int rootfs_cleanup(const char *rootfs);

#endif
