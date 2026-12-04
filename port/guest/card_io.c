/* The memory card library's lowest layer, for the port (code for the game's memory).
 *
 * The SDK's CARD library is compiled as it is. These are the functions of it that talk to the card
 * as a device, written for a card that is an image file (port/host/card.c); the build uses them in
 * place of the library's (the port's definition of a function wins, docs/port.md, "Libraries").
 *
 *   The library's                              here
 *   __CARDRead, __CARDWrite (CARDRdwr.c)        the whole transfer at once, its callback posted
 *   __CARDEraseSector (CARDBios.c)              the same
 *   CARDProbeEx, CARDMountAsync, CARDUnmount    no expansion interface and no unlock sequence: the
 *     (CARDMount.c, which is not compiled)      five system blocks are read and the library's own
 *                                               __CARDVerify judges them, as on the console
 *   CARDGetResultCode, __CARDSync (CARDBios.c)  let the posted callbacks run: there is no interrupt
 *                                               to wait for
 *
 * What the console checks and this does not: that a card's header was made on this very card. The
 * header's serial number is derived from the card's flash ID, which the unlock sequence reads and
 * leaves in the console's SRAM for __CARDVerify to compare. An image carries no flash ID beside its
 * header, so the ID is taken back out of the header at mount: any card whose header is intact is the
 * card it was formatted as. */
#include <dolphin/card.h>
#include <dolphin/dsp.h>
#include <dolphin/dvd.h>
#include <dolphin/os.h>

#include <dolphin/CARDPriv.h>
#include <dolphin/OSRtcPriv.h>

/* port/host/card.c */
u32 port_card_id(s32 chan);
int port_card_read(s32 chan, u32 addr, void *dst, u32 length);
int port_card_write(s32 chan, u32 addr, const void *src, u32 length);
int port_card_erase(s32 chan, u32 addr, u32 length);
void port_card_post(CARDCallback callback, s32 chan, s32 result);
void port_card_poll(void);
void port_card_wait(void);
void port_card_trace(const char *event, s32 chan, s32 result);

/* The library's, without a prototype in its headers. */
s32 __CARDGetControlBlock(s32 chan, CARDControl **pcard);
s32 __CARDPutControlBlock(CARDControl *card, s32 result);
s32 __CARDVerify(CARDControl *card);
void __OSUnlockSramEx(BOOL commit);

/* CARDMount.c: what the fields of the card's ID select. */
static const u32 sector_sizes[8] = {8 * 1024, 16 * 1024, 32 * 1024, 64 * 1024, 128 * 1024, 256 * 1024, 0, 0};
static const u32 latencies[8] = {4, 8, 16, 32, 64, 128, 256, 512};

/* The end of a transfer: what BlockReadCallback and BlockWriteCallback do after the last piece. */
static void transferred(s32 chan, s32 result)
{
    CARDControl *card = &__CARDBlock[chan];
    CARDCallback callback;

    if (!card->apiCallback) __CARDPutControlBlock(card, result);
    callback = card->xferCallback;
    if (callback) {
        card->xferCallback = NULL;
        callback(chan, result);
    }
}

s32 __CARDRead(s32 chan, u32 addr, s32 length, void *dst, CARDCallback callback)
{
    CARDControl *card = &__CARDBlock[chan];
    s32 result = CARD_RESULT_READY;

    if (!card->attached) return CARD_RESULT_NOCARD;
    card->xferCallback = callback;
    card->repeat = 0;
    if (port_card_read(chan, addr, dst, (u32)length)) {
        card->xferred += length;
        card->addr = addr + (u32)length;
        card->buffer = (u8 *)dst + length;
    } else {
        result = CARD_RESULT_IOERROR;
    }
    port_card_post(transferred, chan, result);
    return CARD_RESULT_READY;
}

s32 __CARDWrite(s32 chan, u32 addr, s32 length, void *src, CARDCallback callback)
{
    CARDControl *card = &__CARDBlock[chan];
    s32 result = CARD_RESULT_READY;

    if (!card->attached) return CARD_RESULT_NOCARD;
    card->xferCallback = callback;
    card->repeat = 0;
    if (port_card_write(chan, addr, src, (u32)length)) {
        card->xferred += length;
        card->addr = addr + (u32)length;
        card->buffer = (u8 *)src + length;
    } else {
        result = CARD_RESULT_IOERROR;
    }
    port_card_post(transferred, chan, result);
    return CARD_RESULT_READY;
}

s32 __CARDEraseSector(s32 chan, u32 addr, CARDCallback callback)
{
    CARDControl *card = &__CARDBlock[chan];

    if (!card->attached) return CARD_RESULT_NOCARD;
    port_card_post(callback, chan, port_card_erase(chan, addr, (u32)card->sectorSize) ? CARD_RESULT_READY : CARD_RESULT_IOERROR);
    return CARD_RESULT_READY;
}

s32 CARDGetXferredBytes(s32 chan)
{
    return __CARDBlock[chan].xferred;
}

s32 CARDGetResultCode(s32 chan)
{
    if (chan < 0 || chan >= 2) return CARD_RESULT_FATAL_ERROR;
    port_card_poll();
    return __CARDBlock[chan].result;
}

s32 __CARDSync(s32 chan)
{
    s32 result;

    while ((result = CARDGetResultCode(chan)) == CARD_RESULT_BUSY) port_card_wait();
    return result;
}

s32 CARDProbeEx(s32 chan, s32 *memSize, s32 *sectorSize)
{
    CARDControl *card;
    u32 id;

    if (chan < 0 || 2 <= chan) return CARD_RESULT_FATAL_ERROR;
    card = &__CARDBlock[chan];
    id = port_card_id(chan);
    if (id == 0) return CARD_RESULT_NOCARD;
    if (card->attached) {
        if (card->mountStep < 1) return CARD_RESULT_BUSY;
        if (memSize) *memSize = card->size;
        if (sectorSize) *sectorSize = card->sectorSize;
        return CARD_RESULT_READY;
    }
    if (memSize) *memSize = (s32)(id & 0xFC);
    if (sectorSize) *sectorSize = (s32)sector_sizes[(id & 0x3800) >> 11];
    return CARD_RESULT_READY;
}

static void unmount(s32 chan, s32 result)
{
    CARDControl *card = &__CARDBlock[chan];
    BOOL enabled = OSDisableInterrupts();

    if (card->attached) {
        card->attached = FALSE;
        card->result = result;
        card->mountStep = 0;
    }
    OSRestoreInterrupts(enabled);
}

/* The flash ID this header was formatted with: CARDFormat.c's serial number, taken apart. */
static void adopt_flash_id(s32 chan, const CARDID *id)
{
    OSSramEx *sram = __OSLockSramEx();
    OSTime rand = *(const OSTime *)&id->serial[12];
    int i;

    for (i = 0; i < 12; i++) {
        rand = (rand * 1103515245 + 12345) >> 16;
        sram->flashID[chan][i] = (u8)(id->serial[i] - rand);
        rand = ((rand * 1103515245 + 12345) >> 16) & 0x7FFF;
    }
    __OSUnlockSramEx(TRUE);
}

/* __CARDMountCallback, after the last system block has arrived. */
static void mounted(s32 chan, s32 result)
{
    CARDControl *card = &__CARDBlock[chan];
    CARDCallback callback;

    if (result >= 0) {
        card->mountStep = CARD_MAX_MOUNT_STEP;
        adopt_flash_id(chan, card->workArea);
        result = __CARDVerify(card);
    } else {
        unmount(chan, result);
    }
    port_card_trace("mounted", chan, result);
    callback = card->apiCallback;
    card->apiCallback = 0;
    __CARDPutControlBlock(card, result);
    callback(chan, result);
}

s32 CARDMountAsync(s32 chan, void *workArea, CARDCallback detachCallback, CARDCallback attachCallback)
{
    CARDControl *card;
    BOOL enabled;
    u32 id;
    int step, ok = 1;

    if (chan < 0 || 2 <= chan) return CARD_RESULT_FATAL_ERROR;
    card = &__CARDBlock[chan];
    enabled = OSDisableInterrupts();
    if (card->result == CARD_RESULT_BUSY) {
        OSRestoreInterrupts(enabled);
        return CARD_RESULT_BUSY;
    }
    id = port_card_id(chan);
    if (id == 0) {
        card->attached = FALSE;
        card->result = CARD_RESULT_NOCARD;
        OSRestoreInterrupts(enabled);
        return CARD_RESULT_NOCARD;
    }
    card->result = CARD_RESULT_BUSY;
    card->workArea = workArea;
    card->extCallback = detachCallback; /* never called: a card is not pulled out here */
    card->apiCallback = attachCallback ? attachCallback : __CARDDefaultApiCallback;
    card->exiCallback = 0;
    card->attached = TRUE;
    card->currentDir = 0;
    card->currentFat = 0;
    OSRestoreInterrupts(enabled);

    card->cid = id;
    card->size = (u16)(id & 0xFC);
    card->sectorSize = (s32)sector_sizes[(id & 0x3800) >> 11];
    card->cBlock = (u16)((card->size * 1024 * 1024 / 8) / card->sectorSize);
    card->latency = (s32)latencies[(id & 0x700) >> 8];
    card->mountStep = 2;
    for (step = 0; step < CARD_NUM_SYSTEM_BLOCK; step++) {
        ok &= port_card_read(chan, (u32)card->sectorSize * step, (u8 *)workArea + CARD_SYSTEM_BLOCK_SIZE * step,
                             CARD_SYSTEM_BLOCK_SIZE);
    }
    port_card_post(mounted, chan, ok ? CARD_RESULT_READY : CARD_RESULT_IOERROR);
    return CARD_RESULT_READY;
}

s32 CARDUnmount(s32 chan)
{
    CARDControl *card;
    s32 result = __CARDGetControlBlock(chan, &card);

    if (result < 0) return result;
    unmount(chan, CARD_RESULT_NOCARD);
    port_card_trace("unmounted", chan, CARD_RESULT_READY);
    return CARD_RESULT_READY;
}
