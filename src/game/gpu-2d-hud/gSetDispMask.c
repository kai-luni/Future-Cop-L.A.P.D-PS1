// Categories: Graphics > GPU > Command Queue | Platform > GPU
#include "game/types.h"

typedef struct {
    u8 pad[0x10];
    void (*fn)(s32);
} Context;

extern u8 gGpuDebugLevel[] __asm__("D_8009DDF2");
extern u8 gSetDisplayMaskTraceFormat[] __asm__("D_80012A30");
extern  void (*gLogPrintf)(u8 *, s32) __asm__("D_8009DDEC");
extern Context *gVramWriteCallback __asm__("D_8009DDE8");
extern void gMemset(u8 *, int, unsigned int) __asm__("func_80095830");
void gSetDispMask(s32 arg0) __asm__("func_80092BF4");

/**
 * @brief Sets the GPU display mask and clears cached state when disabling output.
 *
 * @param arg0 Zero disables output; any nonzero value enables it.
 * @return Nothing.
 *
 * @par Globals
 * Reads gGpuDebugLevel (D_8009DDF2), gSetDisplayMaskTraceFormat (D_80012A30),
 * gLogPrintf (D_8009DDEC), and gVramWriteCallback (D_8009DDE8).
 *
 * @par Control flow
 * Traces first if the debug level is at least two. If arg0 is zero, fills the
 * 0x14 bytes at gGpuDebugLevel + 0x6A with 0xFF. Dispatches 0x03000001
 * for zero or 0x03000000 for nonzero.
 *
 * @par Calls
 * Calls gLogPrintf first if tracing is enabled, then gMemset
 * (func_80095830) if disabling output. Finally calls the command
 * callback at offset 0x10 of the GPU context.
 *
 * @par Side effects
 * May emit a debug trace and overwrite the cache block. Always sends one GP1
 * display-enable command through the callback.
 *
 * @par Confirmed
 * D_8009DDF2[0] >= 2 enables the debug hook. Disabling output fills the
 * 0x14-byte cache at D_8009DDF2 + 0x6A with -1. The callback receives
 * GP1 word 0x03000001 when disabling or 0x03000000 when enabling.
 */

void gSetDispMask(s32 arg0)
{
    register u8 *p __asm__("$17") = gGpuDebugLevel;
    s32 mode;
    Context *ctx;
    __asm__("" : "=r"(p) : "0"(p));
    if (p[0] >= 2) {
        gLogPrintf(gSetDisplayMaskTraceFormat, arg0);
    }
    if (arg0 == 0) {
        gMemset(p + 0x6A, -1, 0x14);
    }
    mode = 0x3000001;
    ctx = gVramWriteCallback;
    if (arg0 != 0) {
        mode = 0x3000000;
    }
    ctx->fn(mode);
}
