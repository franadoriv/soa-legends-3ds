/* Forced into every game and library translation unit of the PC build (tools/build/build.py).
 * It only replaces spellings that belong to the original compiler; the game's C is not edited for the
 * port. See docs/port.md. */
#ifndef PORT_SHIM_H
#define PORT_SHIM_H

/* Code that is compiled for the port only (a call into host code, port/host): not the matching build's. */
#define PORT_GUEST 1

/* Section placement only matters to the matching build. */
#define __declspec(x)

/* Inline PowerPC assembly, translated by tools/build/mwfilter.py (port/host/ppc.c). */
double port_psq_l(const void *base, int offset, int gqr);
void port_psq_st(double value, void *base, int offset, int gqr);
void port_set_gqr(int reg, int type);
void port_unsupported_asm(void);

/* The original compiler's floating-point intrinsics (port/host/ppc.c), known to it with their types
 * whether or not a unit declares them. Called through an implicit declaration they would return an int
 * here, which becc cannot convert (the value is lost: the sky map's cells, the ship's speed). The integer
 * ones lose nothing that way, and some units declare them with other integer types. */
double __fabs(double value);
double __frsqrte(double value);
double __fmadd(double a, double b, double c);
double __fnmsub(double a, double b, double c);
float __fmadds(float a, float b, float c);
float __fmsubs(float a, float b, float c);
float __fnmsubs(float a, float b, float c);

/* Variadic functions. The original compiler's va_start is __builtin_va_info(&record), which fills a
 * three-word record; the C library then reads arguments through it. Here the record only carries this
 * compiler's own argument pointer, and vsprintf, vprintf and __va_arg (port/host/varargs.c) take it out
 * again. */
void port_va_info(void *record, char *arguments);

/* Time by kind of work, charged from guest code (port_time.h). */
#include "port_time.h"
#define __builtin_va_info(record) \
    ({ __builtin_va_list port_va__; __builtin_va_start(port_va__, 0); \
       port_va_info((void *)(record), (char *)port_va__); })

#endif
