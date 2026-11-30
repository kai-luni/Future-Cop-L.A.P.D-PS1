// Categories: Game Engine > Front End | Platform > Audio
#include "game/types.h"

extern u8 gPauseFlag __asm__("D_8009F3E8");

extern s32 gPlayNonpositionalSoundEffect(s32 id, s32 arg1) __asm__("func_80046C84");
extern void gOpenPauseOrConfirmMenu(void) __asm__("func_8007F5D0");

/**
 * @brief Leaves the pause menu: plays the cue, clears the flag and restores the screen.
 *
 * Sound 0x49 is started, the pause flag D_8009F3E8 is cleared and func_8007F5D0
 * rebuilds the screen state behind the menu.
 * @param void No parameters.
 * @return Nothing.
 * @par Globals
 * D_8009F3E8 - pause flag, written to 0.
 * @par Control flow
 * Straight line: call, store, call; no branching.
 * @par Calls
 * func_80046C84 - sound cue 0x49 with second argument 0.
 * func_8007F5D0 - screen restore, after the flag store.
 * @par Side effects
 * Plays a sound, clears the pause flag and resumes the game screen.
 * @par Callers
 * Indirect: gSetupFrontEndMenus stores D_8007F618 as gPauseMenuCancelCallback
 * and the screen dispatcher reaches it through the +0x20 callback field of the
 * screen blocks (gDrawGameHubMenu).
 */
void gLeavePauseMenu(void) __asm__("func_8007F618");

void gLeavePauseMenu(void)
{
    gPlayNonpositionalSoundEffect(0x49, 0);
    gPauseFlag = 0;
    gOpenPauseOrConfirmMenu();
}
