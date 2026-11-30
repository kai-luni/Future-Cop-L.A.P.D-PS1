// Categories: Graphics > Text > Font Upload | Resources > Asset Loading
#include "game/types.h"

extern void gRegisterFontBank(s32 value, s32 *source) __asm__("func_80048A14");
void gLoadCfntResource(s32 *source) __asm__("func_80048E9C");

void gLoadCfntResource(s32 *source)
{
    gRegisterFontBank(*source, source);
}

/**
 * @fn void gLoadCfntResource(s32 *source)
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
 * @par Callers
 * Asset dispatch in func_80024EC8.
 */
