// Categories: Platform > Sound | Platform > Streaming Audio
#include "game/types.h"

extern s32 gStreamCommandState __asm__("D_8009F648");

extern s32 gGetStereoSoundMode(void) __asm__("func_800451E0");
extern void gApplyStreamChannelMix(s32 channel, s32 left, s32 right) __asm__("func_8002283C");

void gSetVagmAudioStreamVolume(s32 volume) __asm__("func_80024730");

/**
 * @brief Applies a playback volume to the two VAGM stream channels with stereo or mono panning.
 *
 * @param volume Level passed unchanged to both channels of gApplyStreamChannelMix.
 * @return Nothing.
 *
 * @par Calls
 * gGetStereoSoundMode (func_800451E0) when D_8009F648 is nonzero, then
 * gApplyStreamChannelMix(0, volume, 0) and gApplyStreamChannelMix(1, volume, 0x7F)
 * in stereo, or gApplyStreamChannelMix(0, volume, 0x40) and
 * gApplyStreamChannelMix(1, volume, 0x40) in mono.
 *
 * @par Side effects
 * Updates both stream channel mixes when D_8009F648 is nonzero; a zero command
 * state skips the mode query and both mixes. This is where the sound settings
 * path updates the playing VAGM stream.
 *
 * @par Callers
 * func_800451B4, func_80045238 (asm/us/main.s).
 */
void gSetVagmAudioStreamVolume(s32 volume)
{
    if (gStreamCommandState != 0) {
        if (gGetStereoSoundMode() != 0) {
            gApplyStreamChannelMix(0, volume, 0);
            gApplyStreamChannelMix(1, volume, 0x7F);
        } else {
            gApplyStreamChannelMix(0, volume, 0x40);
            gApplyStreamChannelMix(1, volume, 0x40);
        }
    }
}
