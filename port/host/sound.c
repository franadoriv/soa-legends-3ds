/* Sound hardware: the audio interface that plays the game's output buffers, and the sound processor
 * that fills them. Host code (docs/port.md, "Sound").
 *
 * MusyX, the game's sound library, runs in the big-endian world as it is. On the console it is driven
 * by the audio interface's interrupt: every 5 ms a buffer of 160 stereo frames has been played, MusyX
 * updates its voices, builds a command list and mails it to the sound processor, whose program mixes
 * the next buffer and interrupts when done. Here a retrace queues the audio blocks a video frame
 * lasts (os.c delivers them when the game has interrupts enabled), the mixing is ax.c, called when
 * the command list's address arrives, and the buffers that "play" are written to a WAV file.
 *
 * SOAL_WAV names that file: 32 kHz, 16 bits, stereo, from retrace SOAL_WAV_FROM on. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ax.h"
#include "port_host.h"

#define SAMPLE_RATE 32000
#define BLOCK_FRAMES 160

/* DSPTaskInfo (dolphin/dsp.h): the callbacks, by offset. */
#define TASK_INIT_CALLBACK 0x28
#define TASK_RESUME_CALLBACK 0x2C

typedef void (*AIDCallback)(void);
typedef void (*DSPCallback)(void *task);

static AIDCallback dma_callback;
static uint32_t dma_address, dma_length;
static int dma_running;
static FILE *wav;
static uint32_t wav_frames;

/* -- the WAV file ----------------------------------------------------------------------------------- */

static void wav_header(void)
{
    uint8_t header[44] = "RIFF\0\0\0\0WAVEfmt \x10\0\0\0\x01\0\x02\0";
    uint32_t bytes = wav_frames * 4, values[4] = {36 + bytes, SAMPLE_RATE, SAMPLE_RATE * 4, bytes};
    int i;

    for (i = 0; i < 4; i++) {
        header[4 + i] = (uint8_t)(values[0] >> (8 * i));
        header[24 + i] = (uint8_t)(values[1] >> (8 * i));
        header[28 + i] = (uint8_t)(values[2] >> (8 * i));
        header[40 + i] = (uint8_t)(values[3] >> (8 * i));
    }
    header[32] = 4;  /* bytes per frame */
    header[34] = 16; /* bits per sample */
    memcpy(header + 36, "data", 4);
    fseek(wav, 0, SEEK_SET);
    fwrite(header, 1, sizeof header, wav);
}

static void wav_close(void)
{
    if (!wav) return;
    wav_header();
    fclose(wav);
    wav = NULL;
}

/* The block the audio interface starts playing. The sound processor's output convention is right
 * then left, big-endian (ax.c, OUTPUT); the file wants left then right, little-endian. */
static void play(uint32_t address, uint32_t length)
{
    static int opened;
    const uint8_t *block = port_ram(address, length);
    uint8_t out[BLOCK_FRAMES * 4];
    int16_t speakers[BLOCK_FRAMES * 2];
    uint32_t frames = length / 4, i;

    if (!opened) {
        const char *path = port_setting("SOAL_WAV", NULL);
        opened = 1;
        if (path) {
            wav = fopen(path, "wb");
            if (!wav) port_log("cannot write %s", path);
            else atexit(wav_close);
        }
    }
    if (!block) return;
    if (frames > BLOCK_FRAMES) frames = BLOCK_FRAMES;
    for (i = 0; i < frames; i++) {
        out[4 * i] = block[4 * i + 3], out[4 * i + 1] = block[4 * i + 2]; /* left */
        out[4 * i + 2] = block[4 * i + 1], out[4 * i + 3] = block[4 * i]; /* right */
        speakers[2 * i] = (int16_t)be16(block + 4 * i + 2);
        speakers[2 * i + 1] = (int16_t)be16(block + 4 * i);
    }
    port_live_sound(speakers, frames);
    if (!wav || (long)port_frame < port_setting_number("SOAL_WAV_FROM", 0)) return;
    if (wav_frames == 0) wav_header();
    fwrite(out, 4, frames, wav);
    wav_frames += frames;
}

/* -- the audio interface ---------------------------------------------------------------------------- */

/* One block has been played: the one registered last starts, and the game is told, so that it
 * registers the block after it. */
static void block_finished(void)
{
    if (!dma_running) return;
    play(dma_address, dma_length);
    if (dma_callback) dma_callback();
}

void port_sound_frame(void)
{
    /* A video frame is 1001/60000 s, a block 160/32000 s: 3.3367 blocks per frame. */
    static uint64_t due;

    due += (uint64_t)SAMPLE_RATE * 1001;
    while (due >= (uint64_t)BLOCK_FRAMES * 60000) {
        due -= (uint64_t)BLOCK_FRAMES * 60000;
        if (dma_running) port_post(block_finished);
    }
}

void AIInit(void *stack) { (void)stack; }

AIDCallback AIRegisterDMACallback(AIDCallback callback)
{
    AIDCallback old = dma_callback;
    dma_callback = callback;
    return old;
}

void AIInitDMA(uint32_t address, uint32_t length)
{
    dma_address = address;
    dma_length = length;
}

void AIStartDMA(void) { dma_running = 1; }
void AIStopDMA(void) { dma_running = 0; }
uint32_t AIGetDMAStartAddr(void) { return dma_address; }
uint32_t AIGetDMALength(void) { return dma_length; }
uint32_t AIGetDSPSampleRate(void) { return 0; } /* 32 kHz */
void AISetDSPSampleRate(uint32_t rate) { (void)rate; }

/* -- the sound processor ---------------------------------------------------------------------------- */

static uint32_t task;
static uint32_t list_size;
static int list_expected;
static AxState mixer;

static uint8_t *mixer_ram(void *user, uint32_t address, uint32_t size)
{
    (void)user;
    return port_ram(address, size);
}

static void task_callback(uint32_t offset)
{
    const uint8_t *info = port_ram(task, 0x40);
    DSPCallback callback = info ? (DSPCallback)(uintptr_t)be32(info + offset) : NULL;

    if (callback) callback((void *)(uintptr_t)task);
}

static void started(void) { task_callback(TASK_INIT_CALLBACK); }
static void finished(void) { task_callback(TASK_RESUME_CALLBACK); }

/* Once, as the SDK's: the memory card library calls it again from CARDInit. */
void DSPInit(void)
{
    static int done;

    if (done) return;
    done = 1;
    ax_init(&mixer);
}
void DSPReset(void) {}
void DSPHalt(void) {}
uint32_t DSPGetDMAStatus(void) { return 0; }
uint32_t DSPCheckMailToDSP(void) { return 0; } /* the last mail has been taken */
uint32_t DSPCheckMailFromDSP(void) { return 0; }
uint32_t DSPReadMailFromDSP(void) { return 0; }

/* The program is "loaded" at once; its first interrupt reports that it runs. */
uint32_t DSPAddTask(uint32_t info)
{
    task = info;
    port_post(started);
    return info;
}

/* SOAL_TRACE=sound: the voices of a command list (the parameter blocks behind its command 2), now and
 * then. Offsets are those of _PB in musyx/voice.h. */
static void trace_voices(uint32_t list, uint32_t size)
{
    static uint32_t lists, shown;
    const uint8_t *block = port_ram(list, size);
    uint32_t at = 0, guard = 0;

    lists++;
    while (block && at + 2 <= size && guard++ < 4096) {
        static const uint8_t words[18] = {3, 6, 3, 1, 5, 5, 3, 0, 0, 3, 0, 0, 0, 4, 5, 1, 5, 3};
        unsigned command = be16(block + at);
        if (command > 17 || !words[command] || command == 15) return;
        if (command == 13) { /* continue in another block */
            size = be16(block + at + 6);
            block = port_ram(be32(block + at + 2), size);
            at = 0;
            continue;
        }
        if (command == 2) {
            uint32_t address = be32(block + at + 2);
            while (address) {
                const uint8_t *pb = port_ram(address, AX_PB_SIZE);
                if (!pb) break;
                if (be16(pb + 0x0E) && (shown < 40 || lists % 400 == 0)) {
                    if (shown < 2) {
                        uint32_t aram_size, k;
                        const uint8_t *aram = port_aram(&aram_size) + be32(pb + 0x72) / 2;
                        char text[400] = "";
                        for (k = 0; k < 16; k++) sprintf(text + strlen(text), " %d", (int16_t)be16(pb + 0x7E + 2 * k));
                        port_log("voice %08X: coefficients%s; gain %u", address, text, be16(pb + 0x9E));
                        text[0] = 0;
                        for (k = 0; k < 24; k++) sprintf(text + strlen(text), " %02X", aram[k - 1]);
                        port_log("voice %08X: audio RAM from the byte before its loop start:%s", address, text);
                    }
                    shown++;
                    port_log("voice %08X at list %u: format %u, loop %u/%u, addresses %X..%X at %X, step %X.%04X, "
                             "source %u, envelope %04X%+d, left %04X right %04X, control %X, predictor %02X %d %d",
                             address, lists, be16(pb + 0x70), be16(pb + 0x6E), be16(pb + 0x10), be32(pb + 0x72),
                             be32(pb + 0x76), be32(pb + 0x7A), be16(pb + 0xA6), be16(pb + 0xA8), be16(pb + 0x08),
                             be16(pb + 0x64), (int16_t)be16(pb + 0x66), be16(pb + 0x12), be16(pb + 0x16),
                             be16(pb + 0x0C), be16(pb + 0xA0), (int16_t)be16(pb + 0xA2), (int16_t)be16(pb + 0xA4));
                }
                address = be32(pb);
            }
        }
        at += words[command] * 2;
    }
}

/* MusyX sends two mails per frame (hw_dolphin.c, salStartDsp): 0xBABE and the size of the command
 * list's first block, then the list's address. */
void DSPSendMailToDSP(uint32_t mail)
{
    static unsigned reported;

    if (mail >> 16 == 0xBABE) {
        list_size = mail & 0xFFFF;
        list_expected = 1;
        return;
    }
    if (!list_expected) return;
    list_expected = 0;
    {
        AxHost host;
        host.user = NULL;
        host.ram = mixer_ram;
        host.aram = port_aram(&host.aram_size);
        if (port_trace("sound")) trace_voices(mail, list_size);
        port_time_push(PORT_TIME_SOUND);
        if (ax_run(&mixer, &host, mail, list_size) && reported++ < 8) {
            port_log("sound processor: %s (frame %u)", mixer.message, port_frame);
        }
        port_time_pop();
    }
    port_post_first(finished);
}
