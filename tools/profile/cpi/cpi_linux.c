/* Runs one kernel of kernels.o once, for QEMU to count: cpi_linux KERNEL SIZE ITERATIONS.
 * The instructions of the run are the count with ITERATIONS less the count with 0 (count.py). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cpi.h"

int main(int argc, char **argv) {
    const ProbeKernel *k = NULL;
    uint32_t size, iterations, sum;
    void *data;
    int i;
    if (argc != 4) {
        fprintf(stderr, "usage: cpi_linux KERNEL SIZE ITERATIONS\n");
        return 2;
    }
    for (i = 0; i < probe_kernel_count; i++)
        if (strcmp(probe_kernels[i].name, argv[1]) == 0)
            k = &probe_kernels[i];
    if (!k) {
        fprintf(stderr, "no kernel %s\n", argv[1]);
        return 2;
    }
    size = (uint32_t)strtoul(argv[2], NULL, 0);
    iterations = (uint32_t)strtoul(argv[3], NULL, 0);
    data = aligned_alloc(64, size);
    if (!data)
        return 1;
    memset(data, 0, size);
    k->setup(data, size);
    sum = k->run(data, size, iterations);
    printf("%s %u %u %08x\n", k->name, size, iterations, sum);
    return 0;
}
