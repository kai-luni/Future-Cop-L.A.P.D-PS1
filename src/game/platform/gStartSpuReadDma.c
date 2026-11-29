// Categories: Platform > Hardware Control
#include "game/dma_globals.h"

#include "game/spu_globals.h"

#include "game/types.h"

struct Hardware {
    u8 pad[0x1A6];
    u16 field1A6;
    u16 field1A8;
    u16 field1AA;
};

extern volatile struct Hardware *gSpuRegBasePtr __asm__("D_8009EEA4");
extern u32 *gDma4MemAddrPtr __asm__("D_8009EEA8");
extern u32 *gDma4BlockCtrlPtr __asm__("D_8009EEAC");
extern u32 *gDma4ChannelCtrlPtr __asm__("D_8009EEB0");
extern u32 gSetupGuard __asm__("D_8009EEF4");
extern void gSpuBusyWait(void) __asm__("func_80097990");
extern void gSetSpuDmaReadTiming(void) __asm__("func_80097968");
void gStartSpuReadDma(u32 arg0, u32 arg1, u32 arg2) __asm__("func_800973B4");


/**
 * @brief Starts an SPU read DMA transfer: updates two SPU control fields and
 *        programs the DMA channel 4 (SPU) registers in a fixed sequence.
 *
 * gSpuRegBasePtr (D_8009EEA4) holds 0x1F801C00, the SPU register block base
 * (psx-spx), so +0x1A6 and +0x1AA are the registers at 0x1F801DA6 and
 * 0x1F801DAA. D_8009EEA8/D_8009EEAC/D_8009EEB0 point at the DMA4 MADR/BCR/CHCR
 * cells 0x1F8010C0/0x1F8010C4/0x1F8010C8 (psx-spx DMA register map).
 *
 * @param arg0 Stored verbatim to the DMA4 memory-address cell (MADR).
 * @param arg1 Truncated to 16 bits and stored at +0x1A6 of the SPU register
 *            block.
 * @param arg2 Shifted left 16 bits; (arg2 << 16) | 0x10 is stored to the
 *            DMA4 block-control cell (BCR).
 *
 * @par Calls
 * gSpuBusyWait (func_80097990) twice and gSetSpuDmaReadTiming (func_80097968)
 * once, in the order wait, wait, timing.
 *
 * @par Side effects
 * Writes the +0x1A6 and +0x1AA SPU fields (the latter OR-ed with 0x30),
 * the DMA4 MADR/BCR/CHCR cells, and sets gSetupGuard (D_8009EEF4) to 1 with
 * the fixed channel-control word 0x01000200.
 *
 * @par Callers
 * Unknown: no direct callers are identified in the decompiled tree.
 */
void gStartSpuReadDma(u32 arg0, u32 arg1, u32 arg2)
{
    register u32 control __asm__("$4");
    gSpuRegBasePtr->field1A6 = arg1;
    gSpuBusyWait();
    gSpuRegBasePtr->field1AA |= 0x30;
    __asm__ volatile("" : "+r" (arg2) : : "memory");
    arg2 <<= 16;
    gSpuBusyWait();
    __asm__ volatile("" : "+r" (arg2));
    gSetSpuDmaReadTiming();
    control = 0x01000200;
    __asm__ volatile("" : "+r" (control));
    *gDma4MemAddrPtr = arg0;
    __asm__ volatile("" : "+r" (arg2));
    *gDma4BlockCtrlPtr = arg2 | 0x10;
    gSetupGuard = 1;
    *gDma4ChannelCtrlPtr = control;
}
