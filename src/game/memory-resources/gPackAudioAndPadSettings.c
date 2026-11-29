// Categories: Resources > Save Data | Platform > Sound > Volume | Game Engine > Front End
#include "game/types.h"

extern s32 gGetStereoSoundMode(void) __asm__("func_800451E0");
extern s32 gGetMusicVolume(void) __asm__("func_8004522C");
extern s32 gGetVagmVolumeSetting(void) __asm__("func_80045288");
extern s32 gGetVoiceVolume(void) __asm__("func_800452C8");
extern s32 gIsPadRumbleEnabled(s32 arg0) __asm__("func_8001EB2C");

extern u8 gPresetIndexPerPort __asm__("D_8009FA98");
extern u8 gPort2ControllerPresetIndex[] __asm__("D_8009FA99");
void gPackAudioAndPadSettings(u8 *arg0) __asm__("func_80080A5C");


/**
 * @brief Packs the current audio and pad options into a save/option block.
 *
 * Stores the four volume/mode getters, the two preset bytes and the two
 * rumble flags as the eight bytes arg0[4]..arg0[0xB].
 *
 * @param arg0 Destination block; bytes +0x04..+0x0B are overwritten, every
 *            other byte is left untouched.
 *
 * @par Calls
 * gGetMusicVolume (func_8004522C), gGetVagmVolumeSetting (func_80045288),
 * gGetVoiceVolume (func_800452C8), gGetStereoSoundMode (func_800451E0), then
 * gIsPadRumbleEnabled (func_8001EB2C) for ports 0 and 1, in that order.
 *
 * @par Side effects
 * Overwrites arg0[4] through arg0[0xB] only; the getters and the two global
 * byte loads (D_8009FA98, D_8009FA99) are read-only.
 *
 * @par Callers
 * func_80080B70 (gSaveSelectedProfileToCard), which calls it with the save
 * image + 0x40C and with the profile record + 0x474.
 */
void gPackAudioAndPadSettings(u8 *arg0)
{
    arg0[4] = gGetMusicVolume();
    arg0[5] = gGetVagmVolumeSetting();
    arg0[6] = gGetVoiceVolume();
    arg0[7] = gGetStereoSoundMode();
    arg0[0xA] = gIsPadRumbleEnabled(0);
    arg0[0xB] = gIsPadRumbleEnabled(1);
    arg0[8] = gPresetIndexPerPort;
    arg0[9] = gPort2ControllerPresetIndex[0];
}
