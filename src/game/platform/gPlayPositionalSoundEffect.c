// Categories: Platform > Sound > SE
#include "game/types.h"

extern u8 gSoundIdTable[] __asm__("D_800A1880");

extern s32 gResolveSoundRecordIndex(s32 id, u8 *table, s32 limit) __asm__("func_80045494");
extern s32 gPlaySpatialSoundBankSlot(s32 arg0, s32 arg1, u32 index, s32 arg3, s32 arg4) __asm__("func_80046F9C");
void gPlayPositionalSoundEffect(s32 id, s32 arg1, s32 arg2) __asm__("func_80047284");


/**
 * @brief Plays the sound effect with the given id as a one-shot with caller-supplied position words.
 *
 * @param id Sound effect id, resolved against the SE table D_800A1880 with limit 0x45.
 * @param arg1 Forwarded as the first word of gPlaySpatialSoundBankSlot (source x coordinate).
 * @param arg2 Forwarded as the second word of gPlaySpatialSoundBankSlot (source z coordinate).
 * @return Nothing.
 *
 * @par Calls
 * gResolveSoundRecordIndex(id, D_800A1880, 0x45); on a slot other than 0xFF,
 * gPlaySpatialSoundBankSlot(arg1, arg2, slot, 0, 1). Same table as
 * func_80046C84 but with caller-supplied position words.
 *
 * @par Side effects
 * Starts one sound effect voice when the id resolves; no call at all when it does not.
 *
 * @par Callers
 * func_80025CFC, func_8002F30C, func_8003E984, func_80041880, func_8005F6E8
 * (asm/us/main.s).
 */
void gPlayPositionalSoundEffect(s32 id, s32 arg1, s32 arg2)
{
    s32 slot;

    slot = gResolveSoundRecordIndex(id, gSoundIdTable, 0x45);
    if (slot != 0xFF) {
        gPlaySpatialSoundBankSlot(arg1, arg2, slot, 0, 1);
    }
}
