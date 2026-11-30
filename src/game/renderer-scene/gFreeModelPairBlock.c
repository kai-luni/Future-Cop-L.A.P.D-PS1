// Categories: Graphics > Effects > Object Pool | Utilities > Memory Management
#include "game/types.h"

struct Unk6CA68 {
    void *first;
    void *second;
};

extern void gFreeBlock(void *block) __asm__("func_800181D4");
void gFreeModelPairBlock(struct Unk6CA68 *object) __asm__("func_8006CA68");


/**
 * Frees two stored pointers, then the model pair itself.
 *
 * @param object Valid pair whose first two words contain the member pointers.
 * @par Globals
 * None directly.
 * @par Calls and side effects
 * Calls gFreeBlock (func_800181D4) with object->first (+0x00), object->second
 * (+0x04), then object, in that order. This wrapper forwards null members too
 * and does not clear either member.
 * @par Callers
 * Confirmed: gFreeAttachedEffect (func_8005E074, call at 0x8005E088) and
 * func_8006E814 (call at 0x8006E924).
 */
void gFreeModelPairBlock(struct Unk6CA68 *object)
{
    gFreeBlock(object->first);
    gFreeBlock(object->second);
    gFreeBlock(object);
}
