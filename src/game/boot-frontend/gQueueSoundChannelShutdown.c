// Categories: Game Engine > Audio
#include "game/types.h"

struct SoundChannelSlot {
    u8 unk00[0x0C];
    s32 channel;
    u8 unk10[0x0C];
};

struct SoundSystem {
    s32 bankCount;
    void **banks;
    s32 channelCount;
    struct SoundChannelSlot *channels;
};

extern struct SoundSystem gSoundSystem __asm__("D_800A07A8");

extern void func_80021AB4(u32 mask);
extern void gFlushSoundChannelUpdates(void) __asm__("func_80021E1C");

void gQueueSoundChannelShutdown(void) __asm__("func_80021F3C");

/**
 * @brief Queues all configured sound channels for key-off and flushes the pending
 * sound-channel updates.
 *
 * @param void No parameters.
 * @return Nothing.
 *
 * @par Calls
 * func_80021AB4 with the combined mask, then gFlushSoundChannelUpdates.
 *
 * @par Side effects
 * ORs 1 shifted by each record's +0x0C channel number into one mask over the
 * channelCount 0x1C-byte records in gSoundSystem; func_80021AB4 stores that mask at
 * gSoundSystem +0x18. Every configured record contributes, regardless of its status word.
 *
 * @par Callers
 * gShutdownSoundSystem (func_80021C80).
 */
void gQueueSoundChannelShutdown(void)
{
    struct SoundChannelSlot *slot;
    s32 remaining;
    u32 mask;

    remaining = gSoundSystem.channelCount;
    slot = gSoundSystem.channels;
    mask = 0;
    for (; remaining != 0; remaining--) {
        mask |= 1 << slot->channel;
        slot++;
    }
    func_80021AB4(mask);
    gFlushSoundChannelUpdates();
}
