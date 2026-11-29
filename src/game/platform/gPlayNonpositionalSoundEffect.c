// Categories: Platform > Sound
#include "game/types.h"

extern int gWeaponFireDispatch();
extern int gWeaponSlotUpdate();

extern u8 gSoundIdTable[] __asm__("D_800A1880");

extern s32 gResolveSoundRecordIndex(s32 id, u8 *table, s32 limit) __asm__("func_80045494");
extern s32 gPlaySpatialSoundBankSlot(s32 arg0, s32 arg1, u32 index, s32 arg3, s32 arg4) __asm__("func_80046F9C");
s32 gPlayNonpositionalSoundEffect(s32 id, s32 arg1) __asm__("func_80046C84");


/**
 * @brief Plays the sound effect with the given id and returns its voice handle, or 0 when the id resolves to no record.
 *
 * @param id Sound effect id, resolved against the SE table D_800A1880 with limit 0x45.
 * @param arg1 Playback parameter forwarded to gPlaySpatialSoundBankSlot as its fourth argument.
 * @return The handle from gPlaySpatialSoundBankSlot, or 0 when gResolveSoundRecordIndex returns 0xFF.
 *
 * @par Calls
 * gResolveSoundRecordIndex(id, D_800A1880, 0x45); on a slot other than 0xFF,
 * gPlaySpatialSoundBankSlot(0, 0, slot, arg1, 1), whose result becomes the return value.
 *
 * @par Side effects
 * Starts one sound effect voice when the id resolves; no call at all when it does not.
 *
 * @par Callers
 * 27 call sites in asm/us/main.s: func_800260B8, func_800267C8, func_800271A4,
 * func_80027510, func_8003E984, func_80047088, func_80049260, func_80055988,
 * func_800588D4, func_80058D78, func_8005A154, gWeaponFireDispatch
 * (func_8006ACB0), gWeaponSlotUpdate (func_8006BA50), func_80078DD0,
 * func_8007A3AC, func_8007A4CC, func_8007A7A0, func_8007AB0C, func_8007ABBC,
 * func_8007B854, func_8007C80C, func_8007C940, func_8007D27C, func_8007E1A4,
 * func_8007F1F8, func_8007F618, func_8008125C.
 */
s32 gPlayNonpositionalSoundEffect(s32 id, s32 arg1)
{
    s32 handle;
    s32 slot;

    handle = 0;
    slot = gResolveSoundRecordIndex(id, gSoundIdTable, 0x45);
    if (slot != 0xFF) {
        handle = gPlaySpatialSoundBankSlot(handle, handle, slot, arg1, 1);
    }
    return handle;
}
