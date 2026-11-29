// Categories: Platform > Streaming Audio | Game Engine > Event Queue
#include "game/types.h"

extern u8 gRegisterGuard __asm__("D_8009F69C");
extern u8 gBitFieldState __asm__("D_8009F6B8");
extern u8 gLatchFlag __asm__("D_8009F6C0");
extern s32 gPortraitStreamDeadline __asm__("D_8009F6C4");

extern void func_80023E84(void);
void gStopPortraitStreamAndVoice(void) __asm__("func_80029DD8");


/**
 * @brief Stops the tracked portrait stream voice once and resets the playback state flags.
 *
 * Runs only while the guard byte D_8009F69C is 0.
 *
 * @param void No parameters.
 * @return Nothing.
 *
 * @par Calls
 * gStopTrackedSoundVoice (func_80023E84), which releases the tracked voice
 * handle D_800A0A80 and calls gMarkPortraitVoiceStopped (func_80029720) to
 * clear bit 0x10 of D_8009F6B8.
 *
 * @par Side effects
 * Sets D_8009F69C = 1, clears D_8009F6C4 and D_8009F6C0, then reads D_8009F6B8
 * after the stop call and rewrites it as (value & 0xDF) | 0x08, clearing bit
 * 0x20 and setting bit 0x08. A set guard skips the whole body.
 *
 * @par Callers
 * func_80025B7C, func_80029974, func_80029A60, func_80029EB8, func_8002A26C
 * (asm/us/main.s).
 */
void gStopPortraitStreamAndVoice(void)
{
    u8 flag;

    if (gRegisterGuard == 0) {
        gRegisterGuard = 1;
        func_80023E84();
        flag = gBitFieldState;
        gPortraitStreamDeadline = 0;
        gLatchFlag = 0;
        gBitFieldState = (flag & 0xDF) | 0x8;
    }
}
