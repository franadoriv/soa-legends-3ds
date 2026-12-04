/* Variadic arguments across the two compilers (port/include/port_shim.h). Host code.
 *
 * Game code declares the original compiler's three-word va_list record and hands it to vsprintf,
 * vprintf or __va_arg. In the PC build that record only carries this compiler's argument pointer, in
 * its second word, stored by port_va_info, and the build renames the game's vsprintf and vprintf to
 * the functions below. Library code built with the SDK's own <stdarg.h> uses the real va_list. */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "port_host.h"

void port_va_info(void *record, char *arguments)
{
    memcpy((char *)record + 4, &arguments, sizeof arguments);
}

static char *take(void *record)
{
    char *arguments;
    memcpy(&arguments, (char *)record + 4, sizeof arguments);
    return arguments;
}

int port_vsprintf(char *buffer, const char *format, void *record)
{
    return vsprintf(buffer, format, (va_list)take(record));
}

int port_vprintf(const char *format, void *record)
{
    return vprintf(format, (va_list)take(record));
}

/* The original va_arg: returns where the next argument is. Type 1 is a word, 2 a 64-bit integer and
 * 3 a double. The caller reads it as big-endian memory, so it gets a big-endian copy. */
void *__va_arg(void *record, int type)
{
    static uint8_t copies[16][8];
    static unsigned next;
    char *arguments = take(record);
    uint8_t *copy = copies[next++ & 15];
    int size = type == 1 ? 4 : 8, i;

    for (i = 0; i < size; i++) copy[i] = (uint8_t)arguments[size - 1 - i];
    arguments += size;
    memcpy((char *)record + 4, &arguments, sizeof arguments);
    return copy;
}
