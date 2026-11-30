// Categories: Game Engine > Object Registry | Utilities > Memory Management
#include "game/types.h"

struct Unk60E28Table {
    s32 count;
    void *entries[0x80];
};

extern struct Unk60E28Table *gRegistryTable __asm__("D_8009F800");
extern void *gAllocMemory(s32 size, s32 tag) __asm__("func_80017EBC");
void gAllocSpawnRegistry(void) __asm__("func_80060E28");


/**
 * @brief Allocates and publishes an empty 128-slot spawn registry.
 *
 * Takes no parameters and returns no value.
 *
 * @par Globals
 * Replaces gRegistryTable (D_8009F800) without reading its old value.
 *
 * @par Side effects
 * Requests 0x204 bytes with pool tag 2 from gAllocMemory (func_80017EBC).
 * Publishes the returned pointer, then writes zero to the 32-bit count at
 * offset 0x00. Does not initialize the 128 pointer slots or free a previous
 * table. The allocation result is not checked before the count store.
 *
 * @par Callers
 * Confirmed: gInitializeMissionModule (func_80024A24), call at 0x80024C3C.
 */
void gAllocSpawnRegistry(void)
{
    struct Unk60E28Table *table;

    table = gAllocMemory(0x204, 2);
    gRegistryTable = table;
    table->count = 0;
}
