// Categories: Game Engine > State
#include "game/gpu_globals.h"

extern unsigned int *gGpuGp1PortPtr __asm__("D_8009DEC8");
extern unsigned char gGpuLibPair[] __asm__("D_800A62C8");
void gWriteGpuControlCommandAndCache(unsigned int value) __asm__("func_80094928");


/**
 * Writes a GP1 command and caches its low byte by command ID.
 *
 * @param value Full 32-bit command; bits 31:24 select the cache index.
 * @par Globals
 * Reads gGpuGp1PortPtr (D_8009DEC8) and uses D_800A62C8 as the cache base.
 * @par Calls and side effects
 * Makes no calls. Writes the full word through the GP1 pointer first, then
 * writes bits 7:0 to the byte at D_800A62C8 + (value >> 24).
 * The code combines the high relocation with the literal low offset 0x62C8;
 * that offset is part of the base, not an additional table offset.
 * @par Callers
 * Unknown: address stored at 0x8009DDB8; no direct caller established.
 */
void gWriteGpuControlCommandAndCache(unsigned int value)
{
    register unsigned char *base asm("$1");
    unsigned int index;
    *gGpuGp1PortPtr = value;
    index = value >> 24;
    asm volatile ("lui %0, %%hi(D_800A62C8)\n\taddu %0, %0, %1" : "=r" (base) : "r" (index));
    base[0x62c8] = value;
}
