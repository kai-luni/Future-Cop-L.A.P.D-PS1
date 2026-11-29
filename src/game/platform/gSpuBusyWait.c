// Categories: Platform > SPU | Utilities > Timing
#include "game/types.h"

/**
 * @brief Busy-waits a fixed short count for SPU hardware timing.
 *
 * Multiplies a volatile local by 0xD over 60 iterations (var1 = 0xD, then var1 *= 0xD for
 * var0 = 0..0x3B). No globals are accessed and nothing is returned; the effect is the delay.
 *
 * @param void No parameters.
 * @return void.
 *
 * @par Globals
 * None.
 *
 * @par Calls
 * None.
 *
 * @par Side effects
 * None (consumes CPU cycles via volatile stack arithmetic).
 *
 * @par Callers
 * gSpuResetHardware (func_80096EB8, 9 sites: 0x80096F0C..0x800970EC), gSpuWriteMemBlock
 * (func_80097138, 4 sites: 0x80097170..0x80097250), func_800972F8 (0x8009730C),
 * func_800973B4 (0x800973D4, 0x800973F8).
 */
void gSpuBusyWait(void) __asm__("func_80097990");

void gSpuBusyWait(void)
{
    volatile s32 var0;
    volatile s32 var1;

    var1 = 0xD;
    for (var0 = 0; var0 < 0x3C; var0++) {
        var1 *= 0xD;
    }
}
