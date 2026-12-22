/* SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 duckyduckg <duckyduckg65@gmail.com>
 *
 * Linux 6.18 DMA-BUF Heaps allocator for SDM630/SDM660 OMX VIDC HAL.
 * Uses standard <linux/dma-heap.h> (DMA_HEAP_IOCTL_ALLOC) and <linux/dma-buf.h>
 * with zero legacy ION headers or libion dependencies.
 */
#ifndef __VIDC_DMA_HEAP_H__
#define __VIDC_DMA_HEAP_H__

#include <errno.h>
#include <fcntl.h>
#include <linux/dma-buf.h>
#include <linux/dma-heap.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/ioctl.h>
#include <unistd.h>

#define VIDC_DMA_HEAP_SYSTEM_DEV   "/dev/dma_heap/system"

#define VIDC_DMA_FLAG_CACHED       (1U << 0)
#define VIDC_DMA_FLAG_SECURE       (1U << 31)
#define VIDC_DMA_FLAG_CP_BITSTREAM (1U << 18)
#define VIDC_DMA_FLAG_CP_PIXEL     (1U << 19)
#define VIDC_DMA_FLAG_CP_NON_PIXEL (1U << 20)

struct vidc_dma_alloc_info {
    size_t len;
    unsigned int flags;
};

static inline int vidc_dma_heap_open(bool secure)
{
    /* Mainline Linux 6.18 DMA-BUF heap device nodes (system_heap + cma_heap) */
    static const char *const non_secure_heaps[] = {
        "/dev/dma_heap/system",
        "/dev/dma_heap/default_cma",
        "/dev/dma_heap/reserved",
    };

    /*
     * Mainline Linux 6.18 does not ship a Qualcomm TZ-protected secure DMA-BUF
     * heap driver. Never silently fall back to non-secure /dev/dma_heap/system
     * for secure DRM sessions; fail with -EOPNOTSUPP so Android cleanly uses
     * non-secure / Widevine L3 decode unless a real protected heap exists.
     */
    if (secure)
        return -EOPNOTSUPP;

    for (size_t i = 0; i < (sizeof(non_secure_heaps) / sizeof(non_secure_heaps[0])); ++i) {
        int fd = open(non_secure_heaps[i], O_RDONLY | O_CLOEXEC);
        if (fd >= 0)
            return fd;
    }
    return -errno;
}

static inline int vidc_dma_heap_alloc(int heap_fd, size_t len, int *out_buf_fd)
{
    if (heap_fd < 0 || !out_buf_fd || len == 0)
        return -EINVAL;

    struct dma_heap_allocation_data data = {};
    data.len = (len + 4095U) & ~4095U;
    data.fd_flags = O_RDWR | O_CLOEXEC;
    data.heap_flags = 0;

    if (ioctl(heap_fd, DMA_HEAP_IOCTL_ALLOC, &data) < 0)
        return -errno;

    *out_buf_fd = (int)data.fd;
    return 0;
}

#endif /* __VIDC_DMA_HEAP_H__ */
