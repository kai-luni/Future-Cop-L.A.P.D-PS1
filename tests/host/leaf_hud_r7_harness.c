/* Round 7 HUD leaves: unchanged C bodies, source-derived expectations.
 * Recording stand-ins isolate font loading, digit drawing and GPU callbacks.
 */
#include "leaf_kit.h"

extern void gLoadCfntResource(s32 *source) __asm__("func_80048E9C");
extern void gDrawDebugHexWord(int x, int y, unsigned int value) __asm__("func_80077278");
extern void gFlipDisplayLayer(void) __asm__("func_8001BFA8");
extern void gReloadDefaultFontBank(void) __asm__("func_80048DEC");
extern void gInitFadeLayers(void) __asm__("func_8001BF78");
extern void gSetDispMask(s32 arg0) __asm__("func_80092BF4");

s8 gSelectedLayer __asm__("D_8009F224");
u8 gDisplayEnabled __asm__("D_8009F608");
s32 gCurrentFontBankIndex __asm__("D_8009F76C");
s32 gFontBankCount __asm__("D_8009F364");
u16 gTexBankVramY __asm__("D_8009F76A");
u8 gLayerIndex __asm__("D_8009F225");

static const char register_font[] = "func_80048A14";
static const char draw_digit[] = "func_800770A8";
static const char select_layer[] = "func_8001C088";
static const char load_font[] = "func_80048BF8";
static const char set_offset[] = "func_80091F60";
static const char setup_layers[] = "func_8001BE68";

void record_register(s32 value, s32 *source) __asm__("func_80048A14");
void record_register(s32 value, s32 *source)
{
    fck_record(register_font, value, (s32)source, 0);
}

void record_digit(int x, int y, int nibble) __asm__("func_800770A8");
void record_digit(int x, int y, int nibble)
{
    fck_record(draw_digit, x, y, nibble);
}

void record_layer(s32 layer, u8 enabled) __asm__("func_8001C088");
void record_layer(s32 layer, u8 enabled)
{
    fck_record(select_layer, layer, enabled, 0);
}

void record_load(s32 slot) __asm__("func_80048BF8");
void record_load(s32 slot)
{
    fck_record(load_font, slot, gTexBankVramY, 0);
}

s32 record_offset(s32 value) __asm__("func_80091F60");
s32 record_offset(s32 value)
{
    fck_record(set_offset, value, gLayerIndex, 0);
    return 0;
}

void record_setup(void) __asm__("func_8001BE68");
void record_setup(void)
{
    fck_record(setup_layers, gLayerIndex, 0, 0);
}

/* @leaf 80048E9C source Forwards the first descriptor word and original pointer to one register call. */
static void test_load_cfnt(void)
{
    s32 entries[][2] = {{0, 0x7654}, {-1234567, 0x1234}};
    unsigned i;

    LK_FUNC("func_80048E9C");
    for (i = 0; i < sizeof(entries) / sizeof(entries[0]); i++) {
        fck_log_reset();
        gLoadCfntResource(entries[i]);
        FCK_EQ(fck_log_count, 1, "one registration");
        FCK_CHECK(fck_log[0].name == register_font, "font register callee");
        FCK_EQ(fck_log[0].a0, i == 0 ? 0 : -1234567, "first descriptor word");
        FCK_EQ(fck_log[0].a1, (s32)entries[i], "original descriptor pointer");
    }
}

/* @leaf 80077278 source Draws eight nibbles high to low at seven-pixel intervals on one row. */
static void test_draw_hex_word(void)
{
    static const struct {
        u32 word;
        int x, y;
        u8 digits[8];
    } cases[] = {
        {0, -12, 21, {0, 0, 0, 0, 0, 0, 0, 0}},
        {0x12345678U, 31, -9, {1, 2, 3, 4, 5, 6, 7, 8}},
        {0xFFFFFFFFU, 7, 41, {15, 15, 15, 15, 15, 15, 15, 15}}
    };
    unsigned i;
    int digit;

    LK_FUNC("func_80077278");
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        fck_log_reset();
        gDrawDebugHexWord(cases[i].x, cases[i].y, cases[i].word);
        FCK_EQ(fck_log_count, 8, "exactly eight digits drawn");
        for (digit = 0; digit < 8; digit++) {
            FCK_CHECK(fck_log[digit].name == draw_digit, "seven-segment callee");
            FCK_EQ(fck_log[digit].a0, cases[i].x + 7 * digit, "digit x position");
            FCK_EQ(fck_log[digit].a1, cases[i].y, "digit y stays constant");
            FCK_EQ(fck_log[digit].a2, cases[i].digits[digit], "digit nibble in display order");
        }
    }
}

/* @leaf 8001BFA8 source Passes the opposite layer and unchanged enable byte to the selector. */
static void test_flip_layer(void)
{
    static const struct {
        s8 layer;
        u8 enabled;
        s32 target;
    } cases[] = {
        {0, 0, 1}, {0, 1, 1}, {1, 0, 0}, {1, 1, 0},
        {2, 0x80, 255} /* Covers explicit byte wrapping and raw flag forwarding. */
    };
    unsigned i;

    LK_FUNC("func_8001BFA8");
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        gSelectedLayer = cases[i].layer;
        gDisplayEnabled = cases[i].enabled;
        fck_log_reset();
        gFlipDisplayLayer();
        FCK_EQ(fck_log_count, 1, "one layer selection");
        FCK_CHECK(fck_log[0].name == select_layer, "selector callee");
        FCK_EQ(fck_log[0].a0, cases[i].target, "alternate layer index");
        FCK_EQ(fck_log[0].a1, cases[i].enabled, "unchanged enable byte");
        FCK_EQ(gSelectedLayer, cases[i].layer, "wrapper leaves selection to callee");
    }
}

/* @leaf 80048DEC source Only bank zero with one registered bank sets VRAM Y before loading slot zero. */
static void test_reload_default_font(void)
{
    static const struct {
        s32 index, count;
        int reload;
    } cases[] = {
        {0, 1, 1}, {0, 0, 0}, {0, 2, 0}, {1, 1, 0}, {1, 2, 0}
    };
    unsigned i;

    LK_FUNC("func_80048DEC");
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        gCurrentFontBankIndex = cases[i].index;
        gFontBankCount = cases[i].count;
        gTexBankVramY = 0x4567;
        fck_log_reset();
        gReloadDefaultFontBank();
        FCK_EQ(fck_log_count, cases[i].reload, "reload only when both guards match");
        FCK_EQ(gTexBankVramY, cases[i].reload ? 1 : 0x4567, "VRAM Y changes only on reload");
        if (cases[i].reload) {
            FCK_CHECK(fck_log[0].name == load_font, "font load callee");
            FCK_EQ(fck_log[0].a0, 0, "load slot zero");
            FCK_EQ(fck_log[0].a1, 1, "VRAM Y set before loading");
        }
    }
}

/* @leaf 8001BF78 source Clears the draw-offset word before publishing two layers and calling setup. */
static void test_init_layers(void)
{
    const char *order[] = {set_offset, setup_layers};

    LK_FUNC("func_8001BF78");
    gLayerIndex = 7;
    fck_log_reset();
    gInitFadeLayers();
    fck_expect_order(order, 2, "draw offset then layer setup");
    FCK_EQ(fck_log[0].a0, 0, "zero draw offset");
    FCK_EQ(fck_log[0].a1, 7, "old layer count during offset call");
    FCK_EQ(fck_log[1].a0, 2, "setup sees the new layer count");
    FCK_EQ(gLayerIndex, 2, "new layer count persists");
}

struct DisplayContext {
    u8 pad[0x10];
    void (*fn)(s32);
};

enum { mask_cache_offset = 0x6A, mask_cache_size = 0x14 };
u8 gGpuDebugLevel[0x90] __asm__("D_8009DDF2");
u8 gSetDisplayMaskTraceFormat[] __asm__("D_80012A30") = "SetDispMask(%d)";
void (*gLogPrintf)(u8 *, s32) __asm__("D_8009DDEC");
struct DisplayContext *gVramWriteCallback __asm__("D_8009DDE8");

static const char trace_mask[] = "display trace";
static const char fill_mask[] = "func_80095830";
static const char submit_mask[] = "GP1 dispatch";

static void record_trace(u8 *format, s32 arg)
{
    fck_record(trace_mask, (s32)format, arg, 0);
}

void record_fill(u8 *dest, int value, unsigned int count) __asm__("func_80095830");
void record_fill(u8 *dest, int value, unsigned int count)
{
    u32 offset = (u32)dest - (u32)gGpuDebugLevel;

    fck_record(fill_mask, (s32)dest, value, count);
    /* Leave an out-of-range call in the log without corrupting the fixture. */
    if (offset < sizeof(gGpuDebugLevel) && count <= sizeof(gGpuDebugLevel) - offset) {
        lk_fill(dest, value, count);
    }
}

static void record_dispatch(s32 command)
{
    fck_record(submit_mask, command, gGpuDebugLevel[mask_cache_offset], 0);
}

/* @leaf 80092BF4 source Checks the trace threshold, disable-path cache fill, and both GP1 command words in order. */
static void test_set_disp_mask(void)
{
    static const struct {
        u8 level;
        s32 arg, command;
        int trace, fill;
    } cases[] = {
        {1, 0, 0x03000001, 0, 1},
        {2, 0, 0x03000001, 1, 1},
        {1, 1, 0x03000000, 0, 0},
        {2, -17, 0x03000000, 1, 0}
    };
    struct DisplayContext context;
    const char *order[3];
    unsigned i;
    int step;

    LK_FUNC("func_80092BF4");
    context.fn = record_dispatch;
    gVramWriteCallback = &context;
    gLogPrintf = record_trace;
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        lk_fill(gGpuDebugLevel, 0x5A, sizeof(gGpuDebugLevel));
        gGpuDebugLevel[0] = cases[i].level;
        fck_log_reset();
        gSetDispMask(cases[i].arg);

        step = 0;
        if (cases[i].trace) {
            order[step] = trace_mask;
            FCK_EQ(fck_log[step].a0, (s32)gSetDisplayMaskTraceFormat, "display trace format pointer");
            FCK_EQ(fck_log[step].a1, cases[i].arg, "trace receives original argument");
            step++;
        }
        if (cases[i].fill) {
            order[step] = fill_mask;
            FCK_EQ(fck_log[step].a0, (s32)(gGpuDebugLevel + mask_cache_offset), "cache base");
            FCK_EQ(fck_log[step].a1, -1, "cache fill value");
            FCK_EQ(fck_log[step].a2, mask_cache_size, "cache fill length");
            step++;
        }
        order[step] = submit_mask;
        fck_expect_order(order, step + 1, "optional trace, optional fill, then dispatch");
        FCK_EQ(fck_log[step].a0, cases[i].command, "GP1 display-enable command word");
        FCK_EQ(fck_log[step].a1, cases[i].fill ? 0xFF : 0x5A, "cache byte at dispatch");
        FCK_EQ(gGpuDebugLevel[0], cases[i].level, "debug level unchanged");
        FCK_CHECK(lk_all(gGpuDebugLevel, 1, mask_cache_offset, 0x5A), "bytes before cache unchanged");
        FCK_CHECK(lk_all(gGpuDebugLevel, mask_cache_offset, mask_cache_offset + mask_cache_size,
                         cases[i].fill ? 0xFF : 0x5A), "all cache bytes in expected state");
        FCK_CHECK(lk_all(gGpuDebugLevel, mask_cache_offset + mask_cache_size,
                         sizeof(gGpuDebugLevel), 0x5A), "bytes after cache unchanged");
    }
}

int main(void)
{
    test_load_cfnt();
    test_draw_hex_word();
    test_flip_layer();
    test_reload_default_font();
    test_init_layers();
    test_set_disp_mask();
    return lk_done("leaf_hud_r7");
}
