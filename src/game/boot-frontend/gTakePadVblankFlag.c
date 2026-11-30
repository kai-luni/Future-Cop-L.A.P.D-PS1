// Categories: Game Engine > Dispatch
#include "game/types.h"

extern void gTakePadVblankIrq(void) __asm__("func_8008A5A8");
void gTakePadVblankFlag(void) __asm__("func_80089DE0");


/**
 * @brief Clears the pad VBlank IRQ flag through gTakePadVblankIrq.
 *
 * Takes no parameters and returns no value.
 *
 * @par Globals
 * None accessed directly. The callee reads and clears gPadVblankIrqFlag
 * (D_8009C790).
 *
 * @par Side effects
 * Calls gTakePadVblankIrq (func_8008A5A8) once with no arguments.
 * The wrapper has a void interface; it does not expose the old flag value.
 *
 * @par Callers
 * Unknown: no inbound edge in analysis/edges.json and no direct call or
 * address reference found in asm/us/main.s.
 */
void gTakePadVblankFlag(void)
{
    gTakePadVblankIrq();
}
