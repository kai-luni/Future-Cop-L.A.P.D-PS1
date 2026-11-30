// Categories: Game Engine > Object Registry | Resources > Memory Management
#include "game/types.h"

struct Unk60E28Table;

extern struct Unk60E28Table *gRegistryTable __asm__("D_8009F800");
extern void gFreeBlock(void *block) __asm__("func_800181D4");
void gFreeSpawnRegistry(void) __asm__("func_80060E50");


/**
 * @brief Releases the table referenced by the spawn registry pointer.
 *
 * Takes no parameters and returns no value.
 *
 * @par Globals
 * Reads gRegistryTable (D_8009F800) without changing it.
 *
 * @par Side effects
 * Passes the saved pointer to gFreeBlock (func_800181D4) once, without a
 * NULL check. The global still contains the old pointer after the call;
 * this routine does not dispose of entries individually.
 *
 * @par Callers
 * Confirmed: gResetMissionSubsystems (func_80024D14), call at 0x80024DD8.
 */
void gFreeSpawnRegistry(void)
{
    gFreeBlock(gRegistryTable);
}
