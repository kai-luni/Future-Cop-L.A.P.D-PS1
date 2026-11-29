// Categories: Game Engine > Audio
#include "game/types.h"

struct SoundSystem {
    s32 bankCount;
    void **banks;
};

extern struct SoundSystem gSoundSystem __asm__("D_800A07A8");

extern void func_80021998(s32 index);

void gUnregisterSoundBank(s32 index) __asm__("func_80021DAC");

/**
 * @brief Releases a sound bank by index and clears its table cell.
 *
 * @param index Bank table index to process.
 * @return Nothing.
 *
 * @par Calls
 * func_80021998(index) when the guard passes.
 *
 * @par Side effects
 * Returns without doing anything when bankCount < index, index < 0, or the bank table
 * pointer is null; otherwise zeroes gSoundSystem.banks[index] after the call. The guard
 * is strict, so index == bankCount still proceeds.
 *
 * @par Callers
 * gUnloadAllSoundBanks (func_800217A8), gUnloadCvkSoundBank (func_80023AB4).
 */
void gUnregisterSoundBank(s32 index)
{
    if (gSoundSystem.bankCount < index || index < 0 || gSoundSystem.banks == 0) {
        return;
    }
    func_80021998(index);
    gSoundSystem.banks[index] = 0;
}
