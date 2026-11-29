// Categories: Game Engine > State
#include "game/types.h"

extern u8 gCvkSystemActive __asm__("D_8009F26C");

extern void gFlushSoundChannelUpdates(void) __asm__("func_80021E1C");

void gFlushSoundChannelsIfCvkActive(void) __asm__("func_80023314");

/**
 * @brief Flushes pending sound-channel changes while CVK audio is active.
 *
 * @param void No parameters.
 * @return Nothing.
 *
 * @par Calls
 * gFlushSoundChannelUpdates when gCvkSystemActive is nonzero.
 *
 * @par Side effects
 * Reads the enable byte at D_8009F26C; no other state is touched.
 *
 * @par Callers
 * No direct JAL callers; registered as a screen-mode hook via D_80023314 by
 * gInitCvkStreamSubsystem (func_8002333C) and removed by gShutdownCvkSystem
 * (func_80023478).
 */
void gFlushSoundChannelsIfCvkActive(void)
{
    if (gCvkSystemActive != 0) {
        gFlushSoundChannelUpdates();
    }
}
