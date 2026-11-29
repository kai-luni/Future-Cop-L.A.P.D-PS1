// Categories: Game Engine > State Access
#include "game/types.h"

extern s32 gCdUseDmaFlag __asm__("D_8009C814");

/**
 * @brief Exchanges the CD DMA-mode flag: stores the argument and returns the previous value.
 *
 * Handwritten assembly stub: loads the current word from D_8009C814 into $v0, returns, and
 * stores $a0 into D_8009C814 in the jr delay slot.
 *
 * @param value New value for D_8009C814 (passed in $a0).
 * @return Previous value of D_8009C814 (in $v0).
 *
 * @par Globals
 * D_8009C814 (gCdUseDmaFlag) is read and then overwritten; bit 0 is tested as the DMA-mode
 * flag in the CD command path func_800908D4..func_80090FA0, and the flag is cleared at
 * 0x8008DEF4 (func_8008DEA0).
 *
 * @par Calls
 * None.
 *
 * @par Side effects
 * Updates D_8009C814.
 *
 * @par Callers
 * None: no direct call sites in asm/us/main.s.
 */
void gSetCdUseDmaFlag(void) __asm__("func_80091254");

__asm__(
    ".text\n\t"
    ".set\tnoreorder\n\t"
    ".set\tnoat\n\t"
    ".globl\tfunc_80091254\n\t"
    ".ent\tfunc_80091254\n"
    "func_80091254:\n\t"
    "lui\t$2, %hi(D_8009C814)\n\t"
    "lw\t$2, %lo(D_8009C814)($2)\n\t"
    "lui\t$1, %hi(D_8009C814)\n\t"
    "jr\t$31\n\t"
    "sw\t$4, %lo(D_8009C814)($1)\n\t"
    ".set\tat\n\t"
    ".set\treorder\n\t"
    ".end\tfunc_80091254\n"
);
