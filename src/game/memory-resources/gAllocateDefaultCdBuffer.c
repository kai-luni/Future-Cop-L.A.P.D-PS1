// Categories: Resources > Memory Management | Platform > CD-ROM
#include "game/types.h"

extern void *gAllocMemory(s32 size, s32 tag) __asm__("func_80017EBC");

void *gAllocateDefaultCdBuffer(s32 size) __asm__("func_8001CDD0");

/**
 * @brief Allocates a buffer through the default CD file allocator callback.
 *
 * @param size Requested byte count, passed through unchanged.
 * @return The exact pointer returned by gAllocMemory(size, 2), including NULL.
 *
 * @par Globals
 * None accessed directly.
 *
 * @par Side effects
 * Makes one allocation request with pool tag 2; does not initialize the buffer.
 *
 * @par Callers
 * Confirmed: gInitCdFileSystem (func_8001D248) stores this address in the
 * default allocator slot D_8009F230 at 0x8001D290. gLoadFileAlloc
 * (func_8001E110) calls through that slot, which can also hold a custom
 * allocator. No direct call to this wrapper appears in asm/us/main.s.
 */
void *gAllocateDefaultCdBuffer(s32 size)
{
    return gAllocMemory(size, 2);
}
