// Categories: Graphics > Text > Font Upload | Resources > Asset Loading
#include "game/types.h"

extern void gRegisterFontBank(s32 value, s32 *source) __asm__("func_80048A14");
void gLoadCfntResource(s32 *source) __asm__("func_80048E9C");

/**
 * @brief Registers a font from an asset table entry.
 *
 * @param source Font descriptor whose first word is forwarded by value.
 * @return Nothing.
 *
 * @par Globals
 * None accessed directly.
 *
 * @par Control flow
 * Reads the first word and unconditionally forwards it with the entry pointer.
 *
 * @par Calls
 * gRegisterFontBank (func_80048A14).
 *
 * @par Side effects
 * Does not write the descriptor; registration side effects belong to the callee.
 *
 * @par Confirmed
 * The sole call is gRegisterFontBank(*source, source): the first word
 * supplies the font source header pointer, and the entry is the owner.
 *
 * @par Likely role
 * Adapter for the Cfnt asset case in func_80024EC8, handing the font
 * source and its owning descriptor to the registration helper.
 *
 * @par Callers
 * Asset dispatch in func_80024EC8.
 */

void gLoadCfntResource(s32 *source)
{
    gRegisterFontBank(*source, source);
}
