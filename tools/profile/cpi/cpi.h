/* The kernels of kernels.c, as the two programs that run them see them. */
#ifndef CPI_H
#define CPI_H

#include <stdint.h>

typedef struct {
    const char *name;
    const char *what;
    uint32_t element; /* bytes of data an element takes */
    void (*setup)(void *data, uint32_t size);
    uint32_t (*run)(void *data, uint32_t size, uint32_t iterations);
} ProbeKernel;

extern const ProbeKernel probe_kernels[];
extern const int probe_kernel_count;

#endif
