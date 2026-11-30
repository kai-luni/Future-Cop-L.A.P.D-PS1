// Categories: Game Engine > Object Pool | Resources > Memory Management
#include "game/types.h"

extern void *gNodePoolAllocation __asm__("D_8009F79C");

extern void gFreeBlock(void *block) __asm__("func_800181D4");
void gFreeFragmentNodePool(void) __asm__("func_8004ABBC");


/**
 * @brief Releases the debris fragment pool allocation and clears its base pointer.
 *
 * Takes no parameters and returns no value.
 *
 * @par Globals
 * Reads and clears gNodePoolAllocation (D_8009F79C), the base of the
 * 0x44C0-byte block allocated by gInitDebrisFragmentPool (func_8004AB4C).
 * Does not reset the separate free-list head (D_8009F798).
 *
 * @par Side effects
 * Calls gFreeBlock once with the current value, even if NULL, then writes
 * NULL to gNodePoolAllocation. A second invocation therefore passes NULL.
 *
 * @par Callers
 * Confirmed: gResetMissionSubsystems (func_80024D14), call at 0x80024D48.
 */
void gFreeFragmentNodePool(void)
{
    gFreeBlock(gNodePoolAllocation);
    gNodePoolAllocation = 0;
}
