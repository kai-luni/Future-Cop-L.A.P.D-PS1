// Categories: Resources > Save Data | Resources > Memory Management
#include "game/types.h"

extern u8 *gSaveProfileImage __asm__("D_8009F92C");
extern void gFreeBlock(void *block) __asm__("func_800181D4");
extern void gClearMcStatePtr(void) __asm__("func_80020600");

/**
 * Shuts down the profile save subsystem.
 *
 * @par Globals
 * Reads gSaveProfileImage (D_8009F92C); does not clear that global.
 * @par Calls and side effects
 * First calls gClearMcStatePtr (func_80020600). Then passes the pointer
 * stored at gSaveProfileImage +0x904 to gFreeBlock (func_800181D4), followed
 * by gSaveProfileImage itself. The image must be valid; neither free is guarded.
 * @par Callers
 * Confirmed: gGameMain (func_80076A2C, call at 0x80076B6C) and
 * func_80078530 (call at 0x80078554).
 */
void gShutdownProfileSubsystem(void) __asm__("func_8007FA48");

void gShutdownProfileSubsystem(void)
{
    gClearMcStatePtr();
    gFreeBlock(*(void **)(gSaveProfileImage + 0x904));
    gFreeBlock(gSaveProfileImage);
}
