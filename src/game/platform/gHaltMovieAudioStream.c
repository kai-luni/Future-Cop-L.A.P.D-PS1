// Categories: Platform > Sound | Platform > SPU
#include "game/types.h"

typedef struct {
    u8 pad0[0x8];
    volatile s32 unk8;
    u8 padC[0x7B58];
    volatile u32 unk7B64;
    volatile u32 unk7B68;
    volatile s32 unk7B6C;
    volatile s32 unk7B70;
} Unk8009F4D8;

extern Unk8009F4D8 *gMovieAudioState __asm__("D_8009F4D8");
extern void gSpuSetVoiceKey(s32, u32) __asm__("func_80098C68");
extern u32 gUpdateSpuVoiceNoiseMask(s32, u32) __asm__("func_80098788");

/**
 * @brief Halts movie audio stream playback: clears the stream flag and silences its SPU voices.
 *
 * @par Globals
 * gMovieAudioState (D_8009F4D8) - audio stream state; +0x08 is cleared, +0x7B64/+0x7B68
 * (voice masks) and +0x7B6C/+0x7B70 (noise modes) are read.
 *
 * @par Calls
 * func_80098C68 gSpuSetVoiceKey(0, unk7B64 | unk7B68) keys off both voice masks;
 * func_80098788 gUpdateSpuVoiceNoiseMask(unk7B6C, unk7B64) and
 * gUpdateSpuVoiceNoiseMask(unk7B70, unk7B68) reset SPU registers 0xCC/0xCD for each mask.
 *
 * @par Side effects
 * Clears gMovieAudioState +0x08; updates SPU voice key-off and registers 0xCC/0xCD via the callees.
 *
 * @par Callers
 * Confirmed: gShutdownMovieAudio (func_80087750), the audio stream shutdown path.
 */
void gHaltMovieAudioStream(void) __asm__("func_800876EC");

void gHaltMovieAudioStream(void)
{
    gMovieAudioState->unk8 = 0;
    gSpuSetVoiceKey(0, gMovieAudioState->unk7B64 | gMovieAudioState->unk7B68);
    gUpdateSpuVoiceNoiseMask(gMovieAudioState->unk7B6C, gMovieAudioState->unk7B64);
    gUpdateSpuVoiceNoiseMask(gMovieAudioState->unk7B70, gMovieAudioState->unk7B68);
}
