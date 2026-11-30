// Categories: Graphics > Text > Font Upload
#include "game/types.h"

extern s32 gCurrentFontBankIndex __asm__("D_8009F76C");
extern s32 gFontBankCount __asm__("D_8009F364");
extern u16 gTexBankVramY __asm__("D_8009F76A");

extern void gLoadFontAsset(s32 value) __asm__("func_80048BF8");
void gReloadDefaultFontBank(void) __asm__("func_80048DEC");

/**
 * @brief Re-uploads font 0 when bank 0 is selected and exactly one bank is registered.
 *
 * @return Nothing.
 *
 * @par Globals
 * Reads gCurrentFontBankIndex (D_8009F76C) and gFontBankCount (D_8009F364);
 * writes gTexBankVramY (D_8009F76A) on the reload path.
 *
 * @par Control flow
 * Returns without work unless the selected index is zero and the count is
 * one. Otherwise stores the count in gTexBankVramY before loading slot 0.
 *
 * @par Calls
 * gLoadFontAsset (func_80048BF8) on the reload path only.
 *
 * @par Side effects
 * Sets the texture-bank VRAM Y field and requests a font upload on that path.
 *
 * @par Confirmed
 * The guard is D_8009F76C == 0 && D_8009F364 == 1. On that path,
 * D_8009F76A receives the bank count before func_80048BF8(0) uploads
 * slot 0 to VRAM.
 *
 * @par Likely role
 * Restores the default font after a VRAM disturbance while no second
 * font is active.
 *
 * @par Callers
 * Includes func_80063C5C.
 */

void gReloadDefaultFontBank(void)
{
    if (gCurrentFontBankIndex == 0 && gFontBankCount == 1) {
        gTexBankVramY = gFontBankCount;
        gLoadFontAsset(0);
    }
}
