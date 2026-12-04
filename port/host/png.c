/* A PNG writer for frame dumps: 8-bit RGB, uncompressed (stored deflate blocks), no libraries.
 * Host code. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t crc_table[256];

static uint32_t crc(uint32_t value, const uint8_t *bytes, size_t count)
{
    size_t i;

    if (!crc_table[1]) {
        uint32_t n, k;
        for (n = 0; n < 256; n++) {
            uint32_t c = n;
            for (k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            crc_table[n] = c;
        }
    }
    for (i = 0; i < count; i++) value = crc_table[(value ^ bytes[i]) & 0xFF] ^ (value >> 8);
    return value;
}

static void put32(uint8_t *out, uint32_t value)
{
    out[0] = (uint8_t)(value >> 24);
    out[1] = (uint8_t)(value >> 16);
    out[2] = (uint8_t)(value >> 8);
    out[3] = (uint8_t)value;
}

static void chunk(FILE *file, const char *type, const uint8_t *data, uint32_t size)
{
    uint8_t head[8], tail[4];
    uint32_t sum;

    put32(head, size);
    memcpy(head + 4, type, 4);
    sum = crc(0xFFFFFFFFu, head + 4, 4);
    sum = crc(sum, data, size);
    put32(tail, sum ^ 0xFFFFFFFFu);
    fwrite(head, 1, 8, file);
    fwrite(data, 1, size, file);
    fwrite(tail, 1, 4, file);
}

int port_write_png(const char *path, const uint8_t *rgb, int width, int height)
{
    static const uint8_t signature[8] = {0x89, 'P', 'N', 'G', 13, 10, 26, 10};
    size_t row = (size_t)width * 3 + 1, raw_size = row * (size_t)height, at = 0, out = 2;
    size_t blocks = raw_size / 65535 + 1;
    uint8_t *raw = malloc(raw_size), *stream = malloc(2 + raw_size + blocks * 5 + 4), header[13];
    uint32_t a = 1, b = 0;
    FILE *file;
    int y;

    if (!raw || !stream) {
        free(raw);
        free(stream);
        return 0;
    }
    for (y = 0; y < height; y++) { /* each row: filter type 0, then the pixels */
        raw[row * (size_t)y] = 0;
        memcpy(raw + row * (size_t)y + 1, rgb + (size_t)y * (size_t)width * 3, (size_t)width * 3);
    }
    stream[0] = 0x78; /* zlib header: deflate, 32K window, no preset, check bits */
    stream[1] = 0x01;
    while (at < raw_size) {
        size_t part = raw_size - at > 65535 ? 65535 : raw_size - at;
        stream[out++] = at + part == raw_size; /* final block flag; block type 0 = stored */
        stream[out++] = (uint8_t)part;
        stream[out++] = (uint8_t)(part >> 8);
        stream[out++] = (uint8_t)~part;
        stream[out++] = (uint8_t)(~part >> 8);
        memcpy(stream + out, raw + at, part);
        out += part;
        at += part;
    }
    for (at = 0; at < raw_size; at++) { /* Adler-32 of the uncompressed data */
        a = (a + raw[at]) % 65521;
        b = (b + a) % 65521;
    }
    put32(stream + out, b << 16 | a);
    out += 4;
    file = fopen(path, "wb");
    if (file) {
        fwrite(signature, 1, 8, file);
        put32(header, (uint32_t)width);
        put32(header + 4, (uint32_t)height);
        header[8] = 8;  /* bit depth */
        header[9] = 2;  /* colour type: RGB */
        header[10] = header[11] = header[12] = 0;
        chunk(file, "IHDR", header, 13);
        chunk(file, "IDAT", stream, (uint32_t)out);
        chunk(file, "IEND", header, 0);
        fclose(file);
    }
    free(raw);
    free(stream);
    return file != NULL;
}
