// Categories: Resources > Movie Playback | Graphics > Video Decode
#include "game/types.h"
typedef struct { u8 unk00[0x7B74]; s32 unk7B74; } U;
extern U *gMovieAudioState __asm__("D_8009F4D8");
extern s32 gDivSigned64(u32 lo, u32 hi, s32 a, s32 b) __asm__("func_800966B0");

/**
 * @brief Converts a movie video chunk index into a playback pacing threshold in stream units.
 *
 * @param arg0 Video frame/chunk counter index.
 * @return arg0 << 10 when gMovieAudioState->unk7B74 != 1; otherwise the quotient of the
 *         unsigned 64-bit product arg0 * 0x271000 (multu) by 0xBB5 (2997), computed as
 *         func_800966B0(lo, hi, 0xBB5, 0).
 *
 * @par Globals
 * gMovieAudioState (D_8009F4D8) - mode word at +0x7B74 selects the branch.
 *
 * @par Calls
 * func_800966B0 gDivSigned64 - only on the mode-1 path.
 *
 * @par Side effects
 * None.
 *
 * @par Callers
 * Confirmed: gMovieStreamDemux (func_800879DC), which spins on gMovieAudioClockRead()
 * until it reaches the returned deadline before presenting the frame.
 */
s32 gMovieFrameDeadline(u32 arg0) __asm__("func_80086F58");

s32 gMovieFrameDeadline(u32 arg0)
{
    if (gMovieAudioState->unk7B74 != 1) {
        return arg0 << 10;
    }
    {
        register u32 k __asm__("$2") = 0x271000;
        register u32 lo __asm__("$4");
        register u32 hi __asm__("$5");
        register s32 a2 __asm__("$6");
        register s32 a3 __asm__("$7");
        __asm__ volatile("multu\t%0,%1" : : "r"(arg0), "r"(k));
        __asm__ volatile("addiu\t%0,$0,0" : "=r"(a3));
        a2 = 0xBB5;
        __asm__ volatile("mfhi\t%0" : "=r"(hi) : "r"(a2), "r"(a3));
        __asm__ volatile("mflo\t%0" : "=r"(lo) : "r"(hi));
        return gDivSigned64(lo, hi, a2, a3);
    }
}
