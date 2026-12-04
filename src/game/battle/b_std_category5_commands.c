#include "game/battle/b_std_category5_commands.h"

/* [V] The embedded-label registry retains its canonical generated definition,
 * following the existing b_effect_commands content rule. */
extern bCommandRegistryRecord bStdCategory5CommandRegistry[];
extern s32 memAllocFilled(void **, u32, u8);

static inline s32 dispatch(u32 commandKey, void *commandEntry, UnkTask *task)
{
    bCommandCallback callback = bCommandFindRegistryCallback(commandKey, bStdCategory5CommandRegistry, 19);
    s32 result;
    if (callback != 0) result = callback(commandEntry, task);
    else result = 0;
    return result;
}

/* [V] Each reference body consists only of a return, without accesses or calls. */
void fn_800372E0(void)
{
}

void fn_800372E4(void)
{
}

void fn_800372E8(void)
{
}

void fn_800372EC(void)
{
}

void fn_800372F0(void)
{
}

void fn_800372F4(void)
{
}

void fn_800372F8(void)
{
}

void fn_800372FC(void)
{
}

void fn_80037300(void)
{
}

void fn_80037304(void)
{
}

void fn_80037308(void)
{
}

void fn_8003730C(void)
{
}

void fn_80037310(void)
{
}

void fn_80037314(void)
{
}

void fn_80037318(void)
{
}

void fn_8003731C(void)
{
}

void fn_80037320(void)
{
}

void fn_80037324(void)
{
}

void fn_80037328(void)
{
}

/* NON_MATCHING: bStdDispatchCategory5Command - Three callback/result forms retain only unmatched private table references while the embedded-label registry remains external; all nineteen-commandKey dispatch paths and symbolic destinations agree. */
s32 bStdDispatchCategory5Command(u32 commandKey, void *commandEntry, UnkTask *task)
{
    s32 result = 0;
    switch (commandKey) {
    case 0x50000:
        result = dispatch(commandKey, commandEntry, task);
        break;
    case 0x50001:
        result = dispatch(commandKey, commandEntry, task);
        break;
    case 0x50002:
        result = dispatch(commandKey, commandEntry, task);
        break;
    case 0x50003:
        result = dispatch(commandKey, commandEntry, task);
        break;
    case 0x50004:
        result = dispatch(commandKey, commandEntry, task);
        break;
    case 0x50005:
        result = dispatch(commandKey, commandEntry, task);
        break;
    case 0x50006:
        result = dispatch(commandKey, commandEntry, task);
        break;
    case 0x50007:
        result = dispatch(commandKey, commandEntry, task);
        break;
    case 0x50008:
        result = dispatch(commandKey, commandEntry, task);
        break;
    case 0x50009:
        result = dispatch(commandKey, commandEntry, task);
        break;
    case 0x5000A:
        result = dispatch(commandKey, commandEntry, task);
        break;
    case 0x5000B:
        result = dispatch(commandKey, commandEntry, task);
        break;
    case 0x5000C:
        result = dispatch(commandKey, commandEntry, task);
        break;
    case 0x5000D:
        result = dispatch(commandKey, commandEntry, task);
        break;
    case 0x5000E:
        result = dispatch(commandKey, commandEntry, task);
        break;
    case 0x5000F:
        result = dispatch(commandKey, commandEntry, task);
        break;
    case 0x50010:
        result = dispatch(commandKey, commandEntry, task);
        break;
    case 0x50011:
        result = dispatch(commandKey, commandEntry, task);
        break;
    case 0x50012:
        result = dispatch(commandKey, commandEntry, task);
        break;
    }
    return result;
}

/* NON_MATCHING: bStdAllocCategory5CommandPayload - Three signedness/commandKey forms retain only unmatched generated switch references; all nineteen composite keys, allocation sizes, stores and unsupported routes agree. */
s32 bStdAllocCategory5CommandPayload(bStdEntry *entry)
{
    u32 payloadSize;
    switch (((u32)entry->category << 16) | entry->commandId) {
    case 0x50000:
        payloadSize = 0x24;
        break;
    case 0x50001:
        payloadSize = 0x3C;
        break;
    case 0x50002:
        payloadSize = 0x18;
        break;
    case 0x50003:
        payloadSize = 0x3C;
        break;
    case 0x50004:
        payloadSize = 0x3C;
        break;
    case 0x50005:
        payloadSize = 0x3C;
        break;
    case 0x50006:
        payloadSize = 0x3C;
        break;
    case 0x50007:
        payloadSize = 0x24;
        break;
    case 0x50008:
        payloadSize = 0x18;
        break;
    case 0x50009:
        payloadSize = 0x14;
        break;
    case 0x5000A:
        payloadSize = 0x10;
        break;
    case 0x5000B:
        payloadSize = 0x14;
        break;
    case 0x5000C:
        payloadSize = 0x18;
        break;
    case 0x5000D:
        payloadSize = 0x10;
        break;
    case 0x5000E:
        payloadSize = 0x24;
        break;
    case 0x5000F:
        payloadSize = 0x18;
        break;
    case 0x50010:
        payloadSize = 0x20;
        break;
    case 0x50011:
        payloadSize = 0x20;
        break;
    case 0x50012:
        payloadSize = 0x10;
        break;
    default:
        return 0;
    }
    memAllocFilled(&entry->payload.pointer, payloadSize, 0);
    entry->payloadSize = payloadSize;
    return 1;
}
