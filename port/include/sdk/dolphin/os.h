/* PC build only: found before extern/sdk/include. With PORT_LOW_MEMORY (port/include/port_host.h) the
 * console's memory is not at its addresses: the RAM is at 0x08000000, the hardware area at 0x0C000000 and
 * there is no uncached mirror. The SDK's conversions follow. A physical address keeps the console's value,
 * so the registers that hold one (the graphics FIFO's) read as they do there. */
#include_next <dolphin/os.h>

#if defined(PORT_LOW_MEMORY) && !defined(PORT_SDK_OS_LOW)
#define PORT_SDK_OS_LOW
#undef OS_BASE_CACHED
#undef OS_BASE_UNCACHED
#undef OSPhysicalToCached
#undef OSPhysicalToUncached
#undef OSCachedToPhysical
#undef OSUncachedToPhysical
#undef OSCachedToUncached
#undef OSUncachedToCached
#define OS_BASE_CACHED 0x08000000u
#define OS_BASE_UNCACHED 0x08000000u
/* RAM (below 0x01800000) and the hardware area (0x0C000000) both land at physical | 0x08000000. */
#define OSPhysicalToCached(paddr) ((void *)((u32)(paddr) | OS_BASE_CACHED))
#define OSPhysicalToUncached(paddr) ((void *)((u32)(paddr) | OS_BASE_UNCACHED))
#define OSCachedToPhysical(caddr) ((u32)((u8 *)(caddr) - OS_BASE_CACHED))
#define OSUncachedToPhysical(ucaddr) ((u32)((u8 *)(ucaddr) - OS_BASE_UNCACHED))
#define OSCachedToUncached(caddr) ((void *)(caddr))
#define OSUncachedToCached(ucaddr) ((void *)(ucaddr))
#endif
