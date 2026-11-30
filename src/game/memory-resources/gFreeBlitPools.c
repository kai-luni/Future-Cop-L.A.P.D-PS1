// Categories: Resources > Memory Pools
#include "game/types.h"

extern void func_80017D20(void);
void gFreeBlitPools(void) __asm__("func_80077088");


/**
 * @brief Delegates release of the three fixed pools used around blits.
 *
 * Takes no parameters and returns no value.
 *
 * @par Globals
 * None accessed directly. The callee reads the fixed-pool pointers
 * D_8009FA4C, D_8009FAAC, and D_8009F9D0.
 *
 * @par Side effects
 * Calls gFreeFixedPools (func_80017D20) once with no arguments. The callee
 * passes the three pointers to gFreeBlock in the above order without clearing
 * their slots.
 *
 * @par Callers
 * Confirmed: gGameMain (func_80076A2C), calls at 0x80076BEC (after boot
 * blits) and 0x80076E6C (after the front-end blit path).
 */
void gFreeBlitPools(void)
{
    func_80017D20();
}
