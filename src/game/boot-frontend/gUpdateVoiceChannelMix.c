// Categories: Game Engine > Audio | Platform > Sound > Voices
#include "../../include/game/types.h"

struct TaggedObject {
    u8 pad[0xD];
    s8 tag;
};

extern void gSetSoundChannelMix(s32 tag, s32 *values) __asm__("func_800222CC");

void gUpdateVoiceChannelMix(struct TaggedObject *object, s32 third, s32 second) __asm__("func_800243C4");

/**
 * @brief Applies the supplied level and pan to a voice's channel without changing pitch.
 *
 * @param object Voice descriptor whose signed channel byte sits at +0x0D.
 * @param third Pan value, stored in element 2 of the mix array.
 * @param second Level value, stored in element 1 of the mix array.
 * @return Nothing.
 *
 * @par Calls
 * gSetSoundChannelMix with the tag byte as channel index and a stack mix array holding
 * -1, second, third in elements 0..2.
 *
 * @par Side effects
 * None directly; the callee reads gChannelTable and submits the SPU mix.
 *
 * @par Callers
 * gUpdateSoundVoiceMix (func_80047800).
 */
void gUpdateVoiceChannelMix(struct TaggedObject *object, s32 third, s32 second)
{
    s32 values[3];

    values[1] = second;
    values[2] = third;
    values[0] = -1;
    gSetSoundChannelMix(object->tag, values);
}
