// Categories: Platform > Sound > SE | Graphics > Text
#include "game/types.h"

extern u32 gEffectId __asm__("D_8009FACC");

extern s32 gPlayNonpositionalSoundEffect(s32 id, s32 arg1) __asm__("func_80046C84");
void gPlayPendingSessionSoundEffect(void) __asm__("func_80049260");


/**
 * @brief Plays the pending text-blip effect once and clears the request.
 *
 * D_8009FACC holds the effect id the text engine wants played for the current
 * screen; func_80069B1C stores its address in the text state block at +0xF0,
 * so the renderer writes the id there directly. func_80048EC4 clears it too
 * on a text reset.
 *
 * @return Nothing.
 *
 * @par Calls
 * gPlayNonpositionalSoundEffect(D_8009FACC, 0) when D_8009FACC is nonzero and below 0x82.
 *
 * @par Side effects
 * At most one voice starts per call, and D_8009FACC is zeroed whenever it was
 * nonzero, so the request is consumed exactly once.
 *
 * @par Callers
 * func_800486FC, the frame-close HUD hook of screen mode 4 (asm/us/main.s).
 */
void gPlayPendingSessionSoundEffect(void)
{
    if (gEffectId != 0) {
        if (gEffectId < 0x82) {
            gPlayNonpositionalSoundEffect(gEffectId, 0);
        }
        gEffectId = 0;
    }
}
