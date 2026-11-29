// Categories: Graphics > Sprite/Asset Subsystem | Platform > Interrupts
#include "game/types.h"

extern s32 gSavedSpuTransferCallback __asm__("D_8009F9AC");
extern s32 gSavedSpuTransferMode __asm__("D_8009FA14");
extern s32 gSlotIndexLimit __asm__("D_8009FA80");
extern s32 gSpuTransferWriteIndex __asm__("D_8009F998");
extern s32 gSpuTransferActive __asm__("D_8009FA34");
extern s32 gSpuTransferDispatching __asm__("D_8009FAD0");
extern s32 gInitDoneFlag __asm__("D_8009F9C8");

extern void gPerFrameHook(void) __asm__("D_8002139C");
extern s32 gSpuSetTransferCallback(void (*callback)(void)) __asm__("func_80098FB8");
extern s32 gSpuGetTransferMode(void) __asm__("func_80098F78");
extern void gSpuSetTransferMode(s32 value) __asm__("func_80098F48");
void gInitSpuTransferHook(void) __asm__("func_800211FC");


/**
 * @brief Installs the SPU transfer hook and resets the transfer-queue state.
 *
 * Passes the per-frame hook at D_8002139C to gSpuSetTransferCallback and
 * keeps its return value (the previous callback) in gSavedSpuTransferCallback;
 * keeps the current transfer mode in gSavedSpuTransferMode, then disables
 * transfers with gSpuSetTransferMode(0) and clears the queue words.
 *
 * @return Nothing.
 *
 * @par Calls
 * gSpuSetTransferCallback (func_80098FB8), gSpuGetTransferMode (func_80098F78)
 * and gSpuSetTransferMode (func_80098F48) with 0, in that order.
 *
 * @par Side effects
 * Sets D_8009F9AC and D_8009FA14 from the two getters, zeroes D_8009FA80,
 * D_8009F998, D_8009FA34 and D_8009FAD0, and sets gInitDoneFlag (D_8009F9C8)
 * to 1.
 *
 * @par Environment path
 * Not on the draw path: it hooks the transfer callback of the sound side. It
 * installs the hook at D_8002139C through func_80098FB8, keeps the previous
 * callback and transfer mode, disables transfers by setting mode 0 and clears
 * the four queue state words. Called once during stream initialisation by
 * func_8002333C; func_80021250 undoes it.
 *
 * @par Callers
 * func_8002333C (gInitCvkStreamSubsystem); func_80021250
 * (gShutdownSpuTransferQueue) undoes the hook.
 */
void gInitSpuTransferHook(void)
{
    gSavedSpuTransferCallback = gSpuSetTransferCallback(gPerFrameHook);
    gSavedSpuTransferMode = gSpuGetTransferMode();
    gSpuSetTransferMode(0);
    gSlotIndexLimit = 0;
    gSpuTransferWriteIndex = 0;
    gSpuTransferActive = 0;
    gSpuTransferDispatching = 0;
    gInitDoneFlag = 1;
}
