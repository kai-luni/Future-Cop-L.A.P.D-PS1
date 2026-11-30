// Categories: Gameplay > Weapons > Sound | Platform > Sound > Voices
#include "game/types.h"

struct Unk6C488Stats {
    u8 unk00[0x8A];
    s16 unk8A;
};

struct Unk6C488 {
    u8 unk00[0xAC];
    struct Unk6C488Stats *stats;
};

extern void gRefreshPlayerWeaponSound(struct Unk6C488 *object, s32 state) __asm__("func_80046CF0");
void gRefreshLobeArcWeaponSound(struct Unk6C488 *object) __asm__("func_8006C488");


/**
 * Selects a weapon sound state and refreshes the entity's voice.
 *
 * Reads the signed halfword at stats +0x8A through object +0xAC.
 * A positive value selects 0x33; zero and negative values select 0x32.
 *
 * @param object Entity with a valid stats pointer.
 * @par Globals
 * None directly.
 * @par Calls and side effects
 * Calls gRefreshPlayerWeaponSound (func_80046CF0) once with the original
 * object and chosen state. Does not modify the object or its stats.
 * @par Callers
 * Confirmed: gUpdateDomeFieldEffect (func_8005D8F4, call at 0x8005DB7C).
 */
void gRefreshLobeArcWeaponSound(struct Unk6C488 *object)
{
    s32 state;

    state = 0x32;
    if (object->stats->unk8A > 0) {
        state = 0x33;
    }
    gRefreshPlayerWeaponSound(object, state);
}
