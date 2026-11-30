// Categories: Resources > Memory Management | Game Engine > Game State > Reset
#include "game/types.h"

extern void gFreeTextureDescriptors(void) __asm__("func_8005A220");
void gClearTexDescriptorTable(void) __asm__("func_8005A290");


/**
 * @brief Delegates texture descriptor teardown to gFreeTextureDescriptors.
 *
 * Takes no parameters and returns no value.
 *
 * @par Globals
 * None accessed directly. The callee reads D_8009F7D8 and D_8009F7DC.
 *
 * @par Side effects
 * Calls gFreeTextureDescriptors (func_8005A220) once with no arguments.
 * When the table is non-NULL, the callee frees its entries and the table
 * and clears the table pointer. The callee always zeros the entry count.
 *
 * @par Callers
 * Confirmed: gResetMissionSubsystems (func_80024D14), call at 0x80024D78.
 */
void gClearTexDescriptorTable(void)
{
    gFreeTextureDescriptors();
}
