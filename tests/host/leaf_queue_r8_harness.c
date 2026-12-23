/* Round 8 queue/resource/menu band: 21 unchanged original units under
 * qemu-mipsel. Units of the band that call each other are linked for real
 * (module read rings, CVK pair -> sound bank registration, menu panel ->
 * font bank); callees outside the band are recording stand-ins bound to their
 * retail labels, BIOS string/memory services come from mocks/bios_mock.c.
 *
 * Expectations are worked by hand from the unit bodies ("source" evidence):
 * they pin the current behaviour, not a documented intent. The full-width
 * glyph codes used for 800822CC are the published Shift-JIS values.
 */
/* @link 800195D0 */
/* @link 8001AB00 */
/* @link 8001E4C0 */
/* @link 800210D0 */
/* @link 800219EC */
/* @link 80023528 */
/* @link 80048DEC */
#include "leaf_kit.h"
#include "bios_mock.h"

#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define B(p, o) (*((u8 *)(p) + (o)))

/* ------------------------------------------------------------ D_ fixtures */

s32 gStreamBufferList[0x34 / 4] __asm__("D_800A0B70");
void *gCompletedBuffers[4] __asm__("D_800A0C10");
void *gPendingBuffers[4] __asm__("D_800A0C20");
s32 gCompleteIndex __asm__("D_8009F6A0");
s32 gPendingWriteIndex __asm__("D_8009F6A4");
u8 gModuleReadBusy __asm__("D_8009F6A8");
void *gActiveBuffer __asm__("D_8009F6AC");
s32 gPendingIndex __asm__("D_8009F6B4");

struct { s32 count; void **items; } gSoundSystem __asm__("D_800A07A8");
void *gPendingCvkhNode __asm__("D_8009F270");
void *gPendingCvkbNode __asm__("D_8009F274");
s32 gObjectSlots[8][4] __asm__("D_800A0A00");
void *gCshdNodeSlots[2] __asm__("D_8009F640");
u8 gCvkSystemActive __asm__("D_8009F26C");
s32 gFrameTickCounter __asm__("D_8009FA2C");
s32 gMixerState[0x8C / 4] __asm__("D_800A0968");

u8 *gActivePanel __asm__("D_8009F468");
u8 gTitleConfirmEnabled __asm__("D_8009F46C");
u8 gMenuBackdropIndex __asm__("D_8009F875");
u8 gScreenUploadFlag __asm__("D_8009F876");
s8 gPanelSyncValue __asm__("D_8009F8BC");
u8 gMenuDepth0 __asm__("D_8009F8C0");
u8 gMenuDepth1 __asm__("D_8009F8C1");
u8 gMenuSetupCalled __asm__("D_8009F8CC");
s32 gIdleDeadline __asm__("D_8009F870");
s32 gTitleScreenDeadline __asm__("D_8009F8E8");
s32 gReady1 __asm__("D_8009F8E0");
s32 gReady2 __asm__("D_8009F8E4");
u8 gAudioOptionsMenuMode[1] __asm__("D_800A377D");
s32 gTitleTarget[0x30 / 4] __asm__("D_800A3808");
s32 gCrimeWarHub[0x30 / 4] __asm__("D_800A3868");
s32 gPrecinctHub2P[0x30 / 4] __asm__("D_800A3898");
s32 gPrecinctHub1P[0x30 / 4] __asm__("D_800A38C8");
void *gGameSession[1] __asm__("D_8009FA94");

u8 gGlyphEntryTable[3][0x11C] __asm__("D_800A19A0");
void *gFont __asm__("D_8009F35C");
s32 gFontBankCount __asm__("D_8009F364");
u16 gTexBankVramY __asm__("D_8009F76A");
s32 gCurrentFontBankIndex __asm__("D_8009F76C");

void *gOperationState __asm__("D_8009AB08");
void *gSpecialistModules[5] __asm__("D_8009C1CC");
s32 gModulePrefixCW __asm__("D_8009F3D8");
s32 gModulePrefixPA __asm__("D_8009F3E0");
void *gFragmentFreeList __asm__("D_8009F798");
void *gNodePoolAllocation __asm__("D_8009F79C");
s32 gLiveNodeCount __asm__("D_8009F9DC");
u8 *gSaveProfileImage __asm__("D_8009F92C");
u16 gCharRangeTable[6] __asm__("D_8009AB0C");
u16 gPunctuationTable[0x43] __asm__("D_8009AB18");

s32 gFrameDelta __asm__("D_8009F9FC");
s32 gFrameTickBase __asm__("D_8009FA30");
s32 gGameClock __asm__("D_8009FA60");
s32 gFrameTime __asm__("D_8009FAA4");
u8 gPackedPasswordBytes[11] __asm__("D_800A3938");
u8 gHexDigitTable[16] __asm__("D_8009C1AC");
u8 gOctalDigitTable[8] __asm__("D_8009C1BC");
void *gUnitListHead __asm__("D_8009FA40");

/* -------------------------------------------------------- units under test */

extern void *gServiceModuleReadQueues(s32) __asm__("func_80028E58");
extern void gStartNextModuleBufferRead(void) __asm__("func_80028AB4");
extern s32 gPopCompletedModuleAsset(s32) __asm__("func_800295E8");
extern s32 gRegisterSoundBank(void *, s32, s32, s32, s32) __asm__("func_80021CB0");
extern void gRegisterPendingCvkPair(void) __asm__("func_800236FC");
extern s32 gPollCvkBankSlots(void) __asm__("func_8002385C");
extern void gPollAudioStreamStop(void) __asm__("func_80022654");
extern s32 gPopMenuPanel(void) __asm__("func_80078740");
extern void gActivateMenuPanel(void *, s32) __asm__("func_80078650");
extern void gSyncMenuFontBank(void) __asm__("func_800788B4");
extern void gRouteFrontEndModeMenu(void) __asm__("func_80078210");
extern void gUpdateTitleScreenTimeout(s32) __asm__("func_800778E4");
extern void gConfirmTitleScreen(s32) __asm__("func_80077944");
extern s32 gSelectFontBank(s32) __asm__("func_80048E28");
extern s32 gFindCardFileSlot(void *) __asm__("func_80020C90");
extern s32 gResolveModulePrefix(void *) __asm__("func_800833A8");
extern void gInitDebrisFragmentPool(void) __asm__("func_8004AB4C");
extern void gEncodeProfileNameGlyphs(u8 *) __asm__("func_800822CC");
extern void gWaitForInteractiveFrameTicks(void) __asm__("func_80027E68");
extern void gDecodeCodeDisplay(s32, s32, s32, s32, s32, s32) __asm__("func_8007F128");
extern s32 gTakeArmedLobePoint(void *, s32 *, void *) __asm__("func_8005CED4");
extern void gDrawMapRadarBlips(s32, s32, s32) __asm__("func_8004ED18");

/* ---------------------------------------------------- one ordered call log */

enum {
    C_SEEK = 1, C_READ, C_PARSE, C_UPLOAD, C_FREE, C_INSTALL, C_CVK_DOWN,
    C_STREAM_STOP, C_STREAM_RESTART, C_HOLD_RESET, C_SELECT_ITEM, C_PANEL_CB,
    C_UNLOCKS, C_FONT_ASSET, C_USABLE, C_CARD_DIR, C_ALLOC, C_PAD, C_TEXT,
    C_GTE_LOAD, C_GTE_XFORM, C_BLIP
};

#define LOG_MAX 32
struct Call { s32 id, a, b, c, d; };
static struct Call calls[LOG_MAX];
static int ncalls;

static void add(s32 id, s32 a, s32 b, s32 c, s32 d)
{
    struct Call *p;
    if (ncalls >= LOG_MAX) {
        FCK_CHECK(0, "call log overflow");
        return;
    }
    p = &calls[ncalls++];
    p->id = id;
    p->a = a; p->b = b; p->c = c; p->d = d;
}

static void reset_calls(void)
{
    lk_fill(calls, 0, sizeof(calls));
    ncalls = 0;
}

static void expect(int i, s32 id, s32 a, s32 b, s32 c, s32 d)
{
    FCK_CHECK(i < ncalls, "expected call is present");
    FCK_EQ(calls[i].id, id, "callee");
    FCK_EQ(calls[i].a, a, "callee argument 0");
    FCK_EQ(calls[i].b, b, "callee argument 1");
    FCK_EQ(calls[i].c, c, "callee argument 2");
    FCK_EQ(calls[i].d, d, "callee argument 3");
}

/* --------------------------------------------------- recording stand-ins */

void rec_seek(s32 slot, s32 pos, s32 mode) __asm__("func_8001D6D0");
void rec_seek(s32 slot, s32 pos, s32 mode) { add(C_SEEK, slot, pos, mode, gModuleReadBusy); }
void rec_read(s32 slot, void *p, s32 size, void *cb) __asm__("func_8001DB60");
void rec_read(s32 slot, void *p, s32 size, void *cb) { add(C_READ, slot, (s32)p, size, (s32)cb); }
/* Only its address is used, as the read completion callback. */
void read_done(void) __asm__("func_80028918");
void read_done(void) { FCK_CHECK(0, "completion callback must not run"); }

static void *parse_yields;
void rec_parse(s32 arg) __asm__("func_8002902C");
void rec_parse(s32 arg)
{
    add(C_PARSE, arg, 0, 0, 0);
    if (parse_yields) W(gStreamBufferList, 0x30) = (s32)parse_yields;
}

static s32 upload_result;
s32 rec_upload(void *e, s32 a, s32 cb, s32 ctx) __asm__("func_80021898");
s32 rec_upload(void *e, s32 a, s32 cb, s32 ctx)
{
    add(C_UPLOAD, (s32)e, a, cb, ctx);
    return upload_result;
}
/* Only its address is used, as the upload completion callback. */
void cvk_ready(void) __asm__("func_80023500");
void cvk_ready(void) { FCK_CHECK(0, "upload callback must not run"); }

void rec_free(void *p) __asm__("func_800181D4");
void rec_free(void *p) { add(C_FREE, (s32)p, 0, 0, 0); }
void rec_install(s32 id) __asm__("func_800235D4");
void rec_install(s32 id) { add(C_INSTALL, id, 0, 0, 0); }
void rec_cvk_down(void) __asm__("func_80023478");
void rec_cvk_down(void) { add(C_CVK_DOWN, 0, 0, 0, 0); }
void rec_stream_stop(void) __asm__("func_800226D8");
void rec_stream_stop(void) { add(C_STREAM_STOP, 0, 0, 0, 0); }
void rec_stream_restart(void) __asm__("func_8002A23C");
void rec_stream_restart(void) { add(C_STREAM_RESTART, W(gMixerState, 0x88), 0, 0, 0); }

/* Snapshots the active panel, to pin when the units switch it. */
void rec_hold_reset(void) __asm__("func_800785F8");
void rec_hold_reset(void) { add(C_HOLD_RESET, (s32)gActivePanel, 0, 0, 0); }
void rec_select_item(s32 a, s32 b, s32 c) __asm__("func_800787D8");
void rec_select_item(s32 a, s32 b, s32 c) { add(C_SELECT_ITEM, a, b, c, 0); }
static void panel_cb(void) { add(C_PANEL_CB, (s32)gActivePanel, 0, 0, 0); }
void hub_cb(void) __asm__("D_8007B3F4");
void hub_cb(void) { add(C_PANEL_CB, (s32)gActivePanel, 1, 0, 0); }
void rec_unlocks(void) __asm__("func_8007A168");
void rec_unlocks(void) { add(C_UNLOCKS, (s32)gActivePanel, 0, 0, 0); }
void rec_font_asset(s32 v) __asm__("func_80048BF8");
void rec_font_asset(s32 v) { add(C_FONT_ASSET, v, 0, 0, 0); }

static s32 card_usable;
s32 rec_usable(s32 a) __asm__("func_80020A9C");
s32 rec_usable(s32 a) { add(C_USABLE, a, 0, 0, 0); return card_usable; }
void rec_card_dir(void) __asm__("func_800207CC");
void rec_card_dir(void) { add(C_CARD_DIR, 0, 0, 0, 0); }

static void *alloc_result;
void *rec_alloc(s32 size, s32 tag) __asm__("func_80017EBC");
void *rec_alloc(s32 size, s32 tag) { add(C_ALLOC, size, tag, 0, 0); return alloc_result; }

static s32 clock_step;
void rec_pad(void) __asm__("func_80057864");
void rec_pad(void) { add(C_PAD, 0, 0, 0, 0); gGameClock += clock_step; }

static u8 drawn[16];
static s32 drawn_args[7];
void rec_text(u8 *s, s32 a, s32 b, s32 c, s32 d, s32 e, s32 f, s32 g) __asm__("func_800788F0");
void rec_text(u8 *s, s32 a, s32 b, s32 c, s32 d, s32 e, s32 f, s32 g)
{
    int i;
    add(C_TEXT, 0, 0, 0, 0);
    for (i = 0; i < 11; i++) drawn[i] = s[i];
    drawn_args[0] = a; drawn_args[1] = b; drawn_args[2] = c; drawn_args[3] = d;
    drawn_args[4] = e; drawn_args[5] = f; drawn_args[6] = g;
}

/* GTE stand-ins: the transform is an axis rotation (x,y,z) -> (z,x,y), so the
 * result shows that the unit goes on with the transformed vector. */
void rec_gte_load(s32 *m) __asm__("func_80010820");
void rec_gte_load(s32 *m) { add(C_GTE_LOAD, (s32)m, 0, 0, 0); }
void rec_gte_xform(s32 *in, s32 *out, s32 n) __asm__("func_8001006C");
void rec_gte_xform(s32 *in, s32 *out, s32 n)
{
    s32 x = in[0], y = in[1], z = in[2];
    add(C_GTE_XFORM, x, y, z, n);
    out[0] = z;
    out[1] = x;
    out[2] = y;
}

void rec_blip(void *e, s32 a, s32 b, s32 c) __asm__("func_80065834");
void rec_blip(void *e, s32 a, s32 b, s32 c) { add(C_BLIP, (s32)e, a, b, c); }

/* ------------------------------------------------------ module read queues */

static s32 mod[6][8];
#define M(i) ((s32)mod[i])

static void init_stream(void)
{
    lk_fill(gStreamBufferList, 0, sizeof(gStreamBufferList));
    lk_fill(gCompletedBuffers, 0, sizeof(gCompletedBuffers));
    lk_fill(gPendingBuffers, 0, sizeof(gPendingBuffers));
    lk_fill(mod, 0, sizeof(mod));
    gCompleteIndex = 0;
    gPendingWriteIndex = 0;
    gPendingIndex = 0;
    gModuleReadBusy = 0;
    gActiveBuffer = 0;
    W(gStreamBufferList, 0x00) = 6;        /* file slot */
    W(gStreamBufferList, 0x08) = 0x8000;   /* file position */
    W(gStreamBufferList, 0x1C) = 0x4000;   /* read size */
    reset_calls();
}

/* @leaf 80028AB4 source takes the ring cell, wraps the index at four, stamps the position, raises busy before seek and read; three guards */
static void test_80028AB4(void)
{
    LK_FUNC("func_80028AB4");
    init_stream();
    gPendingIndex = 3;
    gPendingBuffers[3] = mod[0];
    gStartNextModuleBufferRead();
    FCK_EQ(ncalls, 2, "seek and read");
    expect(0, C_SEEK, 6, 0x8000, 0, 1);
    expect(1, C_READ, 6, M(0) + 0x10, 0x4000, (s32)read_done);
    FCK_EQ((s32)gPendingBuffers[3], 0, "cell cleared");
    FCK_EQ(gPendingIndex, 0, "index wraps at four");
    FCK_EQ((s32)gActiveBuffer, M(0), "active buffer published");
    FCK_EQ(mod[0][1], 0x8000, "position stamped at +4");
    FCK_EQ(gModuleReadBusy, 1, "busy");

    /* Guards: empty cell, stop byte, negative file slot. */
    init_stream();
    gStartNextModuleBufferRead();
    gPendingBuffers[0] = mod[0];
    B(gStreamBufferList, 0x20) = 1;
    gStartNextModuleBufferRead();
    B(gStreamBufferList, 0x20) = 0;
    W(gStreamBufferList, 0) = -1;
    gStartNextModuleBufferRead();
    FCK_EQ(ncalls, 0, "no guard lets a read through");
    FCK_EQ((s32)gPendingBuffers[0], M(0), "cell kept");
    FCK_EQ(gPendingIndex, 0, "index kept");
    FCK_EQ(gModuleReadBusy, 0, "not busy");
    W(gStreamBufferList, 0) = 0;
    gStartNextModuleBufferRead();
    FCK_EQ(ncalls, 2, "file slot 0 is valid");
}

/* @leaf 80028E58 source reusable list -> pending ring -> real read start, completion ring -> tail of the parse list, both rings wrap at four */
static void test_80028E58(void)
{
    LK_FUNC("func_80028E58");

    /* Two reusable buffers around the ring seam; the first starts reading. */
    init_stream();
    mod[0][0] = M(1);
    W(gStreamBufferList, 0x10) = M(0);
    gPendingWriteIndex = 3;
    gPendingIndex = 3;
    FCK_EQ((s32)gServiceModuleReadQueues(0), 0, "parse list still empty");
    FCK_EQ(W(gStreamBufferList, 0x10), 0, "reusable list drained");
    FCK_EQ(gPendingWriteIndex, 1, "write index wrapped");
    FCK_EQ((s32)gPendingBuffers[0], M(1), "second buffer waits in cell 0");
    FCK_EQ(mod[0][0], 0, "link cleared on the way");
    FCK_EQ((s32)gActiveBuffer, M(0), "first buffer is reading");
    FCK_EQ(ncalls, 2, "one read started");

    /* Busy: queued, but no second read. */
    init_stream();
    gModuleReadBusy = 1;
    W(gStreamBufferList, 0x10) = M(0);
    gServiceModuleReadQueues(0);
    FCK_EQ(ncalls, 0, "loader busy");
    FCK_EQ((s32)gPendingBuffers[0], M(0), "buffer queued while busy");

    /* Stop byte: the reusable list is left alone, completions still arrive. */
    init_stream();
    B(gStreamBufferList, 0x20) = 1;
    W(gStreamBufferList, 0x10) = M(0);
    gCompletedBuffers[0] = mod[1];
    FCK_EQ((s32)gServiceModuleReadQueues(1), M(1), "completion becomes the head");
    FCK_EQ(W(gStreamBufferList, 0x10), M(0), "stopped: nothing submitted");
    FCK_EQ(ncalls, 0, "stopped: no read");

    /* Three completions across the seam join behind the existing list. */
    init_stream();
    W(gStreamBufferList, 0x14) = M(0);
    mod[0][0] = M(1);
    gCompleteIndex = 2;
    gCompletedBuffers[2] = mod[2];
    gCompletedBuffers[3] = mod[3];
    gCompletedBuffers[0] = mod[4];
    mod[4][0] = 0x1234;          /* stale link, must be cleared */
    FCK_EQ((s32)gServiceModuleReadQueues(1), M(0), "head unchanged");
    FCK_EQ(mod[1][0], M(2), "appended behind the old tail");
    FCK_EQ(mod[2][0], M(3), "in ring order");
    FCK_EQ(mod[3][0], M(4), "across the seam");
    FCK_EQ(mod[4][0], 0, "stale link cleared");
    FCK_EQ(gCompleteIndex, 1, "completion index wrapped");
    FCK_CHECK(!gCompletedBuffers[0] && !gCompletedBuffers[2] && !gCompletedBuffers[3],
              "cells cleared");

    /* The argument is a byte: 0x100 does not collect. */
    init_stream();
    gCompletedBuffers[0] = mod[0];
    FCK_EQ((s32)gServiceModuleReadQueues(0x100), 0, "low byte 0 does not collect");
    FCK_EQ((s32)gCompletedBuffers[0], M(0), "completion stays in the ring");
}

/* @leaf 800295E8 source optional parser pass, pops the head asset and returns its node to the real fixed pool */
static void test_800295E8(void)
{
    static s32 pool[5], node[2][2];

    LK_FUNC("func_800295E8");
    init_stream();
    lk_fill(pool, 0, sizeof(pool));
    pool[3] = 7;
    pool[4] = 0x7000;
    node[0][0] = (s32)node[1];
    node[0][1] = 0x1111;
    node[1][0] = 0;
    node[1][1] = 0x2222;
    W(gStreamBufferList, 0x2C) = (s32)pool;
    W(gStreamBufferList, 0x30) = (s32)node[0];
    parse_yields = 0;
    FCK_EQ(gPopCompletedModuleAsset(0x300), 0x1111, "first asset");
    FCK_EQ(ncalls, 0, "low byte 0: no parser pass");
    FCK_EQ(W(gStreamBufferList, 0x30), (s32)node[1], "head advanced");
    FCK_EQ(pool[4], (s32)node[0], "node back on the free list");
    FCK_EQ(node[0][0], 0x7000, "old free head linked behind it");
    FCK_EQ(pool[3], 8, "free count incremented");

    /* The parser runs before the list is looked at. */
    W(gStreamBufferList, 0x30) = 0;
    parse_yields = node[1];
    FCK_EQ(gPopCompletedModuleAsset(2), 0x2222, "asset delivered by the parser");
    expect(0, C_PARSE, 2, 0, 0, 0);
    parse_yields = 0;
    FCK_EQ(gPopCompletedModuleAsset(1), 0, "empty list");
    FCK_EQ(pool[3], 9, "empty list leaves the pool alone");
}

/* ------------------------------------------------------------ sound banks */

static s32 bank[0x40 / 4], bank_b[8];
static void *bank_table[5];

static void init_banks(void)
{
    int i;
    lk_fill(bank, 0, sizeof(bank));
    B(bank, 4) = 1;              /* one program ... */
    W(bank, 0x10) = 0x20;        /* ... at +0x20 ... */
    B(bank, 0x20) = 1;           /* ... with one sample offset at +0x34 */
    W(bank, 0x34) = 0x30;
    for (i = 0; i < 5; i++) bank_table[i] = 0;
    gSoundSystem.items = bank_table;
    gSoundSystem.count = 2;
    upload_result = 0x5000;
    reset_calls();
}

/* @leaf 80021CB0 source first free or requested slot with an inclusive limit, -1 full, -2 occupied, -3 upload failed, real sample rebasing */
static void test_80021CB0(void)
{
    LK_FUNC("func_80021CB0");
    init_banks();
    bank_table[0] = bank_b;
    FCK_EQ(gRegisterSoundBank(bank, 11, -1, 33, 44), 1, "first free slot");
    FCK_EQ(ncalls, 1, "one upload");
    expect(0, C_UPLOAD, (s32)bank, 11, 33, 44);
    FCK_EQ((s32)bank_table[1], (s32)bank, "bank installed");
    FCK_EQ(W(bank, 8), 0x5000, "SPU address stored");
    FCK_EQ(W(bank, 0x34), 0x5030, "sample offset rebased");

    /* The limit is inclusive: slot 2 is usable with a limit of 2. */
    init_banks();
    bank_table[0] = bank_table[1] = bank_b;
    FCK_EQ(gRegisterSoundBank(bank, 0, -1, 0, 0), 2, "slot equal to the limit");
    init_banks();
    bank_table[0] = bank_table[1] = bank_table[2] = bank_b;
    FCK_EQ(gRegisterSoundBank(bank, 0, -1, 0, 0), -1, "table full");
    FCK_EQ(ncalls, 0, "full: no upload");
    FCK_EQ((s32)bank_table[3], 0, "full: nothing installed");

    init_banks();
    FCK_EQ(gRegisterSoundBank(bank, 0, 1, 0, 0), 1, "requested slot");
    FCK_EQ((s32)bank_table[0], 0, "earlier free slot not used");
    FCK_EQ(gRegisterSoundBank(bank_b, 0, 1, 0, 0), -2, "requested slot occupied");
    FCK_EQ(ncalls, 1, "occupied: no upload");
    bank_table[0] = bank_b;
    FCK_EQ(gRegisterSoundBank(bank, 0, 0, 0, 0), -2, "slot 0 is a request, not a search");

    init_banks();
    upload_result = 0;
    FCK_EQ(gRegisterSoundBank(bank, 0, 0, 0, 0), -3, "upload address 0 is a failure");
    FCK_EQ((s32)bank_table[0], 0, "failed upload not installed");
    FCK_EQ(W(bank, 0x34), 0x30, "failed upload not rebased");
}

static s32 cvkh[8], cvkb[8];

static void init_cvk(void)
{
    static u16 group[2 + 2 * 3];
    static void *group_node;
    int i;

    init_banks();
    lk_fill(gObjectSlots, 0, sizeof(gObjectSlots));
    for (i = 0; i < 8; i++) B(gObjectSlots[i], 0) = 0xFF;
    group[1] = 2;                /* two groups: ids 5 and 0x109 */
    group[2] = 5;
    group[5] = 0x109;
    group_node = group;
    gCshdNodeSlots[0] = 0;
    gCshdNodeSlots[1] = &group_node;
    cvkh[0] = (s32)bank;
    cvkh[7] = 0x109;
    cvkb[0] = 0x6000;
    cvkb[7] = 0x109;
    gPendingCvkhNode = cvkh;
    gPendingCvkbNode = cvkb;
    gFrameTickCounter = 100;
}

/* @leaf 800236FC source matching pair with a known group registers in the first free slot via the real bank registration; rejects free both nodes, a failed upload only drops the pointers */
static void test_800236FC(void)
{
    int i;

    LK_FUNC("func_800236FC");
    init_cvk();
    B(gObjectSlots[0], 0) = 0;
    bank_table[0] = bank_b;
    gRegisterPendingCvkPair();
    FCK_EQ(ncalls, 1, "one upload, nothing freed");
    expect(0, C_UPLOAD, (s32)bank, 0x6000, (s32)cvk_ready, 1);
    FCK_EQ(B(gObjectSlots[1], 0), 1, "bank index");
    FCK_EQ(B(gObjectSlots[1], 1), 0x09, "group id stored as a byte");
    FCK_EQ(B(gObjectSlots[1], 2), 1, "state: upload pending");
    FCK_EQ(gObjectSlots[1][1], (s32)cvkh, "header node kept");
    FCK_EQ(gObjectSlots[1][2], (s32)cvkb, "body node kept");
    FCK_EQ(gObjectSlots[1][3], 1600, "deadline tick + 1500");
    FCK_CHECK(!gPendingCvkhNode && !gPendingCvkbNode, "pending pair consumed");

    init_cvk();
    gRegisterPendingCvkPair();
    FCK_EQ(B(gObjectSlots[0], 2), 1, "the search starts at slot 0");

    /* Only one half has arrived: wait. */
    init_cvk();
    gPendingCvkbNode = 0;
    gRegisterPendingCvkPair();
    FCK_EQ(ncalls, 0, "incomplete pair");
    FCK_EQ((s32)gPendingCvkhNode, (s32)cvkh, "first half stays pending");

    /* Rejections: different ids, unknown group, no free slot. */
    init_cvk();
    cvkb[7] = 5;
    gRegisterPendingCvkPair();
    FCK_EQ(ncalls, 2, "id mismatch frees both");
    expect(0, C_FREE, (s32)cvkh, 0, 0, 0);
    expect(1, C_FREE, (s32)cvkb, 0, 0, 0);
    FCK_CHECK(!gPendingCvkhNode && !gPendingCvkbNode, "rejected pair consumed");
    init_cvk();
    cvkh[7] = cvkb[7] = 6;
    gRegisterPendingCvkPair();
    FCK_EQ(ncalls, 2, "unknown group frees both");
    init_cvk();
    for (i = 0; i < 8; i++) B(gObjectSlots[i], 0) = i;
    gRegisterPendingCvkPair();
    FCK_EQ(ncalls, 2, "no free slot frees both");
    init_cvk();
    for (i = 0; i < 7; i++) B(gObjectSlots[i], 0) = i;
    gRegisterPendingCvkPair();
    FCK_EQ(B(gObjectSlots[7], 2), 1, "the eighth slot is usable");

    /* Failed upload: slot untouched, pointers dropped, nodes NOT freed. */
    init_cvk();
    upload_result = -1;
    gRegisterPendingCvkPair();
    FCK_EQ(ncalls, 1, "failed upload frees nothing");
    FCK_EQ(calls[0].id, C_UPLOAD, "only the upload ran");
    FCK_EQ(B(gObjectSlots[0], 0), 0xFF, "slot still free");
    FCK_CHECK(!gPendingCvkhNode && !gPendingCvkbNode, "pointers dropped");
}

/* @leaf 8002385C source state 2 frees and installs, state 1 waits (returns 0) until the deadline has passed, expiry shuts down and stops the scan */
static void test_8002385C(void)
{
    LK_FUNC("func_8002385C");
    init_cvk();
    B(gObjectSlots[0], 2) = 2;
    gCvkSystemActive = 0;
    FCK_EQ(gPollCvkBankSlots(), 1, "inactive system is ready");
    FCK_EQ(ncalls, 0, "inactive system is not scanned");

    /* First and last slot ready, the last one without a block. */
    gCvkSystemActive = 1;
    B(gObjectSlots[0], 1) = 3;
    gObjectSlots[0][2] = (s32)cvkb;
    B(gObjectSlots[7], 1) = 0xF0;
    B(gObjectSlots[7], 2) = 2;
    FCK_EQ(gPollCvkBankSlots(), 1, "nothing pending");
    FCK_EQ(ncalls, 3, "one free, two installs");
    expect(0, C_FREE, (s32)cvkb, 0, 0, 0);
    expect(1, C_INSTALL, 3, 0, 0, 0);
    expect(2, C_INSTALL, -16, 0, 0, 0);
    FCK_EQ(gObjectSlots[0][2], 0, "block pointer cleared");
    FCK_EQ(B(gObjectSlots[0], 2), 0, "slot done");
    FCK_EQ(B(gObjectSlots[7], 2), 0, "last slot done");

    /* A pending slot reports 0 up to and including its deadline tick. */
    init_cvk();
    B(gObjectSlots[2], 2) = 1;
    gObjectSlots[2][3] = 100;
    B(gObjectSlots[5], 2) = 2;
    FCK_EQ(gPollCvkBankSlots(), 0, "still loading");
    FCK_EQ(ncalls, 1, "later slots are still served");
    expect(0, C_INSTALL, 0, 0, 0, 0);

    /* One tick later the system goes down and the scan ends. */
    B(gObjectSlots[5], 2) = 2;
    gFrameTickCounter = 101;
    reset_calls();
    FCK_EQ(gPollCvkBankSlots(), 1, "expired");
    FCK_EQ(ncalls, 1, "shutdown only");
    expect(0, C_CVK_DOWN, 0, 0, 0, 0);
    FCK_EQ(B(gObjectSlots[5], 2), 2, "slots behind the expiry not served");
}

/* @leaf 80022654 source active stream only: stop request wins over the deadline, an expired deadline is cleared before the restart */
static void test_80022654(void)
{
    LK_FUNC("func_80022654");
    lk_fill(gMixerState, 0, sizeof(gMixerState));
    gFrameTickCounter = 50;
    W(gMixerState, 0x0C) = 1;
    W(gMixerState, 0x88) = 1;
    reset_calls();
    gPollAudioStreamStop();
    FCK_EQ(ncalls, 0, "inactive stream");
    W(gMixerState, 0x04) = 1;
    gPollAudioStreamStop();
    FCK_EQ(ncalls, 1, "stop request");
    expect(0, C_STREAM_STOP, 0, 0, 0, 0);
    FCK_EQ(W(gMixerState, 0x88), 1, "deadline untouched by the stop");
    W(gMixerState, 0x0C) = 0;
    W(gMixerState, 0x88) = 50;
    reset_calls();
    gPollAudioStreamStop();
    FCK_EQ(ncalls, 0, "the deadline tick itself is not expired");
    W(gMixerState, 0x88) = 49;
    gPollAudioStreamStop();
    FCK_EQ(ncalls, 1, "expired deadline");
    expect(0, C_STREAM_RESTART, -1, 0, 0, 0);
}

/* ------------------------------------------------------------ menu panels */

static s32 panel_a[0x30 / 4], panel_b[0x30 / 4];

static void init_menu(void)
{
    lk_fill(panel_a, 0, sizeof(panel_a));
    lk_fill(panel_b, 0, sizeof(panel_b));
    B(panel_a, 3) = 0xFF;
    B(panel_b, 3) = 0xFF;
    gActivePanel = (u8 *)panel_a;
    gMenuBackdropIndex = 0x71;
    gScreenUploadFlag = 0x72;
    gMenuDepth0 = 3;
    gMenuDepth1 = 4;
    gMenuSetupCalled = 5;
    gPanelSyncValue = 0;
    gFontBankCount = 3;
    gCurrentFontBankIndex = 0;
    gFont = 0;
    gTexBankVramY = 0;
    reset_calls();
}

/* @leaf 80048E28 source index >= count rejected without a write, otherwise index, 0x11C-stride entry and the real default reload (bank 0 of one) */
static void test_80048E28(void)
{
    LK_FUNC("func_80048E28");
    init_menu();
    FCK_EQ(gSelectFontBank(2), 1, "last bank");
    FCK_EQ(gCurrentFontBankIndex, 2, "index stored");
    FCK_EQ((s32)gFont, (s32)gGlyphEntryTable + 0x238, "entry stride 0x11C");
    FCK_EQ(gSelectFontBank(3), 0, "index equal to the count");
    FCK_EQ(gCurrentFontBankIndex, 2, "rejected index not stored");
    FCK_EQ((s32)gFont, (s32)gGlyphEntryTable + 0x238, "rejected bank not bound");
    FCK_EQ(ncalls, 0, "no reload for a non-default bank");
    gFontBankCount = 1;
    FCK_EQ(gSelectFontBank(0), 1, "the only bank");
    FCK_EQ(ncalls, 1, "default bank reloaded");
    expect(0, C_FONT_ASSET, 0, 0, 0, 0);
    FCK_EQ((s32)gFont, (s32)gGlyphEntryTable, "first entry");
}

/* @leaf 800788B4 source rebinds the real font bank only when the panel's signed byte +8 differs from the cached one */
static void test_800788B4(void)
{
    LK_FUNC("func_800788B4");
    init_menu();
    B(panel_a, 8) = 2;
    gSyncMenuFontBank();
    FCK_EQ(gPanelSyncValue, 2, "cache updated");
    FCK_EQ(gCurrentFontBankIndex, 2, "bank selected");
    gCurrentFontBankIndex = 1;
    gSyncMenuFontBank();
    FCK_EQ(gCurrentFontBankIndex, 1, "equal value does not reselect");
    /* An out-of-range bank is cached although the selection is refused. */
    B(panel_a, 8) = 7;
    gSyncMenuFontBank();
    FCK_EQ(gPanelSyncValue, 7, "refused bank is cached");
    FCK_EQ(gCurrentFontBankIndex, 1, "refused bank is not selected");
}

/* @leaf 80078650 source push links the parent and syncs the font, replace does neither; enter callback, item focus per layout, hub callback twice, optional backdrop */
static void test_80078650(void)
{
    LK_FUNC("func_80078650");

    /* Push onto a two-column panel (layout 2). */
    init_menu();
    B(panel_b, 3) = 4;
    B(panel_b, 4) = 9;
    B(panel_b, 5) = 2;
    B(panel_b, 8) = 1;
    W(panel_b, 0x10) = (s32)panel_cb;
    gActivateMenuPanel(panel_b, 1);
    FCK_EQ((s32)gActivePanel, (s32)panel_b, "panel active");
    FCK_EQ(W(panel_b, 0x24), (s32)panel_a, "parent linked");
    FCK_EQ(gPanelSyncValue, 1, "font synced on push");
    FCK_EQ(gMenuDepth0 | gMenuDepth1 | gMenuSetupCalled, 0, "input state cleared");
    FCK_EQ(gMenuBackdropIndex, 4, "backdrop");
    FCK_EQ(gScreenUploadFlag, 9, "upload flag");
    FCK_EQ(ncalls, 4, "hold reset, enter, two focus passes");
    expect(0, C_HOLD_RESET, (s32)panel_b, 0, 0, 0);
    expect(1, C_PANEL_CB, (s32)panel_b, 0, 0, 0);
    expect(2, C_SELECT_ITEM, 0, 1, 0, 0);
    expect(3, C_SELECT_ITEM, 0, 1, 1, 0);

    /* Replace: no parent link, no font sync, backdrop -1 keeps the old one. */
    init_menu();
    B(panel_b, 5) = 4;
    B(panel_b, 8) = 1;
    gActivateMenuPanel(panel_b, 0);
    FCK_EQ(W(panel_b, 0x24), 0, "no parent on replace");
    FCK_EQ(gPanelSyncValue, 0, "no font sync on replace");
    FCK_EQ(gMenuBackdropIndex, 0x71, "backdrop kept");
    FCK_EQ(gScreenUploadFlag, 0x72, "upload flag kept");
    FCK_EQ(ncalls, 2, "layout 4 has one focus pass");
    B(panel_b, 5) = 1;
    reset_calls();
    gActivateMenuPanel(panel_b, 0);
    FCK_EQ(ncalls, 2, "layout 1 has one focus pass");
    B(panel_b, 5) = 3;
    reset_calls();
    gActivateMenuPanel(panel_b, 0);
    FCK_EQ(ncalls, 3, "layout 3 has two focus passes");

    /* The game hub callback runs again after the focus pass. */
    init_menu();
    W(panel_b, 0x10) = (s32)hub_cb;
    gActivateMenuPanel(panel_b, 0);
    FCK_EQ(ncalls, 4, "hub callback twice");
    expect(1, C_PANEL_CB, (s32)panel_b, 1, 0, 0);
    expect(3, C_PANEL_CB, (s32)panel_b, 1, 0, 0);
}

/* @leaf 80078740 source root panel returns 0 untouched; otherwise exit callback, parent restore, input reset, real font sync, optional backdrop */
static void test_80078740(void)
{
    LK_FUNC("func_80078740");
    init_menu();
    W(panel_a, 0x14) = (s32)panel_cb;
    FCK_EQ(gPopMenuPanel(), 0, "root panel");
    FCK_EQ(ncalls, 0, "root: exit callback not run");
    FCK_EQ(gMenuDepth0, 3, "root: input state kept");

    W(panel_a, 0x24) = (s32)panel_b;
    B(panel_b, 3) = 0x80;
    B(panel_b, 4) = 6;
    B(panel_b, 8) = 2;
    FCK_EQ(gPopMenuPanel(), 1, "parent restored");
    FCK_EQ(ncalls, 2, "exit callback and hold reset");
    expect(0, C_PANEL_CB, (s32)panel_a, 0, 0, 0);
    expect(1, C_HOLD_RESET, (s32)panel_b, 0, 0, 0);
    FCK_EQ((s32)gActivePanel, (s32)panel_b, "parent active");
    FCK_EQ(gMenuDepth0 | gMenuDepth1 | gMenuSetupCalled, 0, "input state cleared");
    FCK_EQ(gCurrentFontBankIndex, 2, "parent font bank");
    FCK_EQ(gMenuBackdropIndex, 0x80, "parent backdrop, only 0xFF means none");
    FCK_EQ(gScreenUploadFlag, 6, "parent upload flag");

    init_menu();
    W(panel_a, 0x24) = (s32)panel_b;
    FCK_EQ(gPopMenuPanel(), 1, "no exit callback is fine");
    FCK_EQ(gMenuBackdropIndex, 0x71, "backdrop -1 keeps the old one");
    FCK_EQ(gScreenUploadFlag, 0x72, "upload flag kept with it");
}

static s32 session[0x60 / 4];

static void route(s32 players, s32 split)
{
    init_menu();
    lk_fill(gCrimeWarHub, 0, sizeof(gCrimeWarHub));
    lk_fill(gPrecinctHub1P, 0, sizeof(gPrecinctHub1P));
    lk_fill(gPrecinctHub2P, 0, sizeof(gPrecinctHub2P));
    B(gCrimeWarHub, 5) = 0x55;
    gReady1 = 7;
    gReady2 = 8;
    gAudioOptionsMenuMode[0] = 9;
    gGameSession[0] = session;
    W(session, 0x0C) = players;
    W(session, 0x5C) = split;
    gRouteFrontEndModeMenu();
    FCK_EQ(calls[0].id, C_UNLOCKS, "unlocks refreshed first");
    FCK_EQ(calls[0].a, (s32)panel_a, "while the old panel is active");
}

/* @leaf 80078210 source players x mode picks one of three hubs through the real activation; one player keeps the ready flags, two clear them; Crime War visibility follows the player count */
static void test_80078210(void)
{
    LK_FUNC("func_80078210");
    route(1, 1);
    FCK_EQ((s32)gActivePanel, (s32)gPrecinctHub1P, "one player, Precinct Assault");
    FCK_EQ(gAudioOptionsMenuMode[0], 1, "options mode 1");
    FCK_EQ(gReady1, 7, "ready flag 1 kept");
    FCK_EQ(gReady2, 8, "ready flag 2 kept");
    FCK_EQ(B(gCrimeWarHub, 5), 0x55, "Crime War panel untouched");

    route(1, 0);
    FCK_EQ((s32)gActivePanel, (s32)gCrimeWarHub, "one player, Crime War");
    FCK_EQ(B(gCrimeWarHub, 5), 1, "visible for one player");
    FCK_EQ(gAudioOptionsMenuMode[0], 1, "options mode 1");

    route(2, 1);
    FCK_EQ((s32)gActivePanel, (s32)gPrecinctHub2P, "two players, Precinct Assault");
    FCK_EQ(gAudioOptionsMenuMode[0], 0, "options mode 0");
    FCK_EQ(gReady1, 0, "ready flag 1 cleared");
    FCK_EQ(gReady2, 0, "ready flag 2 cleared");
    FCK_EQ(B(gCrimeWarHub, 5), 0x55, "Crime War panel untouched");

    route(2, 0);
    FCK_EQ((s32)gActivePanel, (s32)gCrimeWarHub, "two players, Crime War");
    FCK_EQ(B(gCrimeWarHub, 5), 0, "hidden for two players");
}

/* @leaf 800778E4 source phase 0 only: idle deadline always pushed by 0x2328, menu opened (real activation and font sync) strictly after the title deadline; plus the confirm handler 80077944 from the same file */
static void test_800778E4(void)
{
    LK_FUNC("func_800778E4");
    init_menu();
    lk_fill(gTitleTarget, 0, sizeof(gTitleTarget));
    B(gTitleTarget, 8) = 1;
    gFrameTickCounter = 1000;
    gTitleScreenDeadline = 1000;
    gIdleDeadline = 5;
    gTitleConfirmEnabled = 0;
    gUpdateTitleScreenTimeout(1);
    FCK_EQ(gIdleDeadline, 5, "other phases do nothing");
    gUpdateTitleScreenTimeout(0);
    FCK_EQ(gIdleDeadline, 1000 + 0x2328, "idle deadline extended");
    FCK_EQ((s32)gActivePanel, (s32)panel_a, "deadline tick itself: still the title");
    FCK_EQ(gTitleConfirmEnabled, 0, "confirm still off");
    gTitleScreenDeadline = 999;
    gUpdateTitleScreenTimeout(0);
    FCK_EQ((s32)gActivePanel, (s32)gTitleTarget, "menu opened");
    FCK_EQ(W(gTitleTarget, 0x24), 0, "replaces, does not push");
    FCK_EQ(gTitleConfirmEnabled, 1, "confirm enabled");
    FCK_EQ(gCurrentFontBankIndex, 1, "font follows the new panel");

    /* The unit file also holds func_80077944: confirm (phase 3) moves the
     * title deadline to the next tick, once the confirm flag is set. */
    gActivePanel = (u8 *)panel_a;
    gTitleScreenDeadline = 9000;
    gConfirmTitleScreen(2);
    FCK_EQ(gTitleScreenDeadline, 9000, "only phase 3 confirms");
    gTitleConfirmEnabled = 0;
    gConfirmTitleScreen(3);
    FCK_EQ(gTitleScreenDeadline, 9000, "confirm needs the flag");
    gTitleConfirmEnabled = 1;
    gIdleDeadline = 5;
    gConfirmTitleScreen(3);
    FCK_EQ(gTitleScreenDeadline, 1001, "deadline is the next tick");
    FCK_EQ(gIdleDeadline, 1000 + 0x2328, "the timeout update runs at once");
    FCK_EQ((s32)gActivePanel, (s32)panel_a, "but does not switch in the same tick");
}

/* --------------------------------------------------- names, card, profile */

/* @leaf 80020C90 source state-1 slots only, first equal name wins, 0 for a miss or an unusable card */
static void test_80020C90(void)
{
    static struct { s32 unk; s32 state[16]; void *name[16]; } card;
    static u8 save[] = "BASLUS-00739";
    static u8 other[] = "BASLUS-00738";
    static u8 wanted[] = "BASLUS-00739";
    int i;

    LK_FUNC("func_80020C90");
    for (i = 0; i < 16; i++) {
        card.state[i] = 1;
        card.name[i] = other;
    }
    gOperationState = &card;
    card.name[4] = save;
    card.state[4] = 2;           /* same name, but not a file slot */
    card.name[9] = save;
    card.name[15] = save;
    card_usable = 1;
    reset_calls();
    FCK_EQ(gFindCardFileSlot(wanted), 9, "first state-1 match");
    FCK_EQ(ncalls, 2, "result check, then directory parse");
    expect(0, C_USABLE, 1, 0, 0, 0);
    expect(1, C_CARD_DIR, 0, 0, 0, 0);
    card.name[9] = other;
    FCK_EQ(gFindCardFileSlot(wanted), 15, "last slot is searched");
    card.state[15] = 0;
    FCK_EQ(gFindCardFileSlot(wanted), 0, "miss");
    card.state[15] = 1;
    card_usable = 0;
    reset_calls();
    FCK_EQ(gFindCardFileSlot(wanted), 0, "unusable card");
    FCK_EQ(ncalls, 1, "unusable card is not parsed");
}

/* @leaf 800833A8 source any of the five listed names takes the PA prefix word, everything else CW; the search stops at the match */
static void test_800833A8(void)
{
    static u8 n0[] = "A.mis", n1[] = "B.mis", n2[] = "C.mis", n3[] = "D.mis", n4[] = "E.mis";
    static u8 q0[] = "A.mis", q4[] = "E.mis", miss[] = "a.mis";

    LK_FUNC("func_800833A8");
    gSpecialistModules[0] = n0;
    gSpecialistModules[1] = n1;
    gSpecialistModules[2] = n2;
    gSpecialistModules[3] = n3;
    gSpecialistModules[4] = n4;
    gModulePrefixCW = 0x111;
    gModulePrefixPA = 0x222;
    fcm_bios_reset();
    FCK_EQ(gResolveModulePrefix(q0), 0x222, "first name");
    FCK_EQ(fcm_bios.calls, 1, "stops at the match");
    FCK_EQ(gResolveModulePrefix(q4), 0x222, "last name");
    FCK_EQ(fcm_bios.calls, 6, "five more comparisons");
    FCK_EQ(gResolveModulePrefix(miss), 0x111, "case-sensitive miss");
    FCK_EQ(fcm_bios.calls, 11, "a miss compares all five");
}

/* @leaf 800822CC source clears exactly 0x40 bytes at +4 and writes one byte-swapped Shift-JIS glyph per character through the real encoder */
static void test_800822CC(void)
{
    static s32 image[0x50 / 4];
    static u8 name[] = "Ab 1\x01Z";
    static u8 full[] = "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAZ";

    LK_FUNC("func_800822CC");
    /* {base, first}: full-width digits, capitals and small letters. */
    gCharRangeTable[0] = 0x824F; gCharRangeTable[1] = '0';
    gCharRangeTable[2] = 0x8260; gCharRangeTable[3] = 'A';
    gCharRangeTable[4] = 0x8281; gCharRangeTable[5] = 'a';
    gPunctuationTable[0] = 0x8140;   /* ideographic space */
    lk_fill(image, 0xCC, sizeof(image));
    gSaveProfileImage = (u8 *)image;
    gEncodeProfileNameGlyphs(name);
    FCK_EQ((u16)H(image, 4), 0x6082, "A = 82 60");
    FCK_EQ((u16)H(image, 6), 0x8282, "b = 82 82");
    FCK_EQ((u16)H(image, 8), 0x4081, "space = 81 40");
    FCK_EQ((u16)H(image, 10), 0x5082, "1 = 82 50");
    FCK_EQ((u16)H(image, 12), 0, "control character leaves an empty cell");
    FCK_EQ((u16)H(image, 14), 0x7982, "Z = 82 79");
    FCK_CHECK(lk_all(image, 16, 0x44, 0), "rest of the 0x40-byte field cleared");
    FCK_CHECK(lk_all(image, 0, 4, 0xCC) && lk_all(image, 0x44, 0x50, 0xCC),
              "neighbouring bytes untouched");

    /* 32 characters fill the field; no terminator is written behind it. */
    gEncodeProfileNameGlyphs(full);
    FCK_EQ((u16)H(image, 0x42), 0x7982, "last cell used");
    FCK_CHECK(lk_all(image, 0x44, 0x50, 0xCC), "no terminator behind the field");
}

/* @leaf 8004AB4C source zeroed 200-node pool, 199 links at +0x48 with stride 0x58, both heads and the live counter set, null allocation tolerated */
static void test_8004AB4C(void)
{
    static u8 pool[0x44C0 + 8];
    int i, linked = 0;

    LK_FUNC("func_8004AB4C");
    lk_fill(pool, 0xCC, sizeof(pool));
    alloc_result = pool;
    gLiveNodeCount = 12;
    reset_calls();
    gInitDebrisFragmentPool();
    FCK_EQ(ncalls, 1, "one allocation");
    expect(0, C_ALLOC, 0x44C0, 2, 0, 0);
    FCK_EQ((s32)gFragmentFreeList, (s32)pool, "free head");
    FCK_EQ((s32)gNodePoolAllocation, (s32)pool, "allocation kept");
    FCK_EQ(gLiveNodeCount, 0, "no live nodes");
    for (i = 0; i < 199; i++)
        if (W(pool, i * 0x58 + 0x48) == (s32)pool + (i + 1) * 0x58) linked++;
    FCK_EQ(linked, 199, "every node links to its neighbour");
    FCK_EQ(W(pool, 199 * 0x58 + 0x48), 0, "the 200th node ends the list");
    FCK_CHECK(lk_all(pool, 0, 0x48, 0) && lk_all(pool, 0x4C, 0x58, 0), "node body zeroed");
    FCK_CHECK(lk_all(pool, 0x44C0, 0x44C8, 0xCC), "nothing written behind the pool");

    alloc_result = 0;
    gLiveNodeCount = 12;
    gInitDebrisFragmentPool();
    FCK_EQ((s32)gFragmentFreeList, 0, "failed allocation: empty free list");
    FCK_EQ((s32)gNodePoolAllocation, 0, "failed allocation: no block");
    FCK_EQ(gLiveNodeCount, 0, "failed allocation: counter still cleared");
}

/* ------------------------------------------------- pacing, code, drawing */

/* @leaf 80027E68 source polls the pad until five ticks have passed, caps the stored delta at 300 but advances the base by the full time */
static void test_80027E68(void)
{
    LK_FUNC("func_80027E68");
    gGameClock = 100;
    gFrameTickBase = 100;
    clock_step = 2;
    reset_calls();
    gWaitForInteractiveFrameTicks();
    FCK_EQ(ncalls, 3, "polled until the difference reached 6");
    FCK_EQ(gFrameDelta, 6, "delta");
    FCK_EQ(gFrameTickBase, 106, "base advanced");
    FCK_EQ(gFrameTime, 106, "frame time");

    clock_step = 5;
    reset_calls();
    gWaitForInteractiveFrameTicks();
    FCK_EQ(ncalls, 1, "exactly five ticks are enough");
    FCK_EQ(gFrameDelta, 5, "minimum delta");

    gFrameTickBase = 0;
    gGameClock = 0;
    clock_step = 300;
    gWaitForInteractiveFrameTicks();
    FCK_EQ(gFrameDelta, 300, "300 passes");
    clock_step = 301;
    gWaitForInteractiveFrameTicks();
    FCK_EQ(gFrameDelta, 300, "301 is capped");
    FCK_EQ(gFrameTickBase, 601, "the base is not capped");
}

static int drawn_is(const char *s)
{
    int i;
    for (i = 0; i < 11; i++)
        if (drawn[i] != (u8)s[i]) return 0;
    return 1;
}

/* @leaf 8007F128 source ten symbols: (byte + i) & 15 in the 16-letter table for even i, & 7 in the 8-digit table for odd i; fixed argument order */
static void test_8007F128(void)
{
    static const char hex[] = "ABCDEFGHJKLMNPQR";
    static const char oct[] = "01234567";
    int i;

    LK_FUNC("func_8007F128");
    for (i = 0; i < 16; i++) gHexDigitTable[i] = hex[i];
    for (i = 0; i < 8; i++) gOctalDigitTable[i] = oct[i];
    lk_fill(gPackedPasswordBytes, 0, sizeof(gPackedPasswordBytes));
    reset_calls();
    gDecodeCodeDisplay(1, 2, 3, 4, 5, 6);
    FCK_EQ(ncalls, 1, "one draw");
    FCK_CHECK(drawn_is("A1C3E5G7J1"), "zero bytes show the position offset");
    FCK_EQ(drawn_args[0], 1, "x");
    FCK_EQ(drawn_args[1], 2, "y");
    FCK_EQ(drawn_args[2], 3, "colour");
    FCK_EQ(drawn_args[3], 0, "constant 0");
    FCK_EQ(drawn_args[4], 5, "align x");
    FCK_EQ(drawn_args[5], 6, "align y");
    FCK_EQ(drawn_args[6], 4, "font argument goes last");
    lk_fill(gPackedPasswordBytes, 0xFF, sizeof(gPackedPasswordBytes));
    gDecodeCodeDisplay(0, 0, 0, 0, 0, 0);
    FCK_CHECK(drawn_is("R0B2D4F6H0"), "the sum wraps inside each table");
}

/* @leaf 8005CED4 source first armed of twelve lobes: scaled, transformed, facing test (dot >= 0) unless flag 4, centre added, lobe disarmed */
static void test_8005CED4(void)
{
    static s32 field[0x1C0 / 4], record[0x1C / 4], targ[0x5C / 4];
    s32 out[3];

    LK_FUNC("func_8005CED4");
    lk_fill(field, 0, sizeof(field));
    lk_fill(record, 0, sizeof(record));
    lk_fill(targ, 0, sizeof(targ));
    W(field, 0) = (s32)record;
    W(field, 0x3C) = 1000;
    W(field, 0x40) = 2000;
    W(field, 0x44) = 3000;
    H(field, 0x48) = 0x200;
    reset_calls();
    FCK_EQ(gTakeArmedLobePoint(field, out, targ), 0, "no armed lobe");
    FCK_EQ(ncalls, 0, "nothing transformed");

    /* Lobe 2: ((v >> 4) * 0x200) >> 8 = v >> 3 -> (0x20, -0x40, 8). */
    W(field, 2 * 0x1C + 0x58) = 0x100;
    W(field, 2 * 0x1C + 0x5C) = -0x200;
    W(field, 2 * 0x1C + 0x60) = 0x40;
    B(field, 2 * 0x1C + 0x71) = 0xFF;
    B(field, 5 * 0x1C + 0x71) = 1;
    /* Transformed to (8, 0x20, -0x40). Target straight along +y: dot > 0. */
    W(targ, 0x50) = 1000;
    W(targ, 0x54) = 2000 + 0x10000;
    W(targ, 0x58) = 3000;
    FCK_EQ(gTakeArmedLobePoint(field, out, targ), 1, "facing lobe");
    FCK_EQ(ncalls, 2, "matrix load and transform");
    expect(0, C_GTE_LOAD, (s32)field + 0x18, 0, 0, 0);
    expect(1, C_GTE_XFORM, 0x20, -0x40, 8, 1);
    FCK_EQ(out[0], 1008, "x = centre + 8");
    FCK_EQ(out[1], 2032, "y = centre + 0x20");
    FCK_EQ(out[2], 2936, "z = centre - 0x40");
    FCK_EQ(B(field, 2 * 0x1C + 0x71), 0xFE, "only the armed bit is cleared");
    FCK_EQ(B(field, 5 * 0x1C + 0x71), 1, "later lobe stays armed");

    /* Target behind the lobe: rejected, still armed, later lobes not tried. */
    B(field, 2 * 0x1C + 0x71) = 1;
    W(targ, 0x54) = 2000 - 0x10000;
    FCK_EQ(gTakeArmedLobePoint(field, out, targ), 0, "lobe faces away");
    FCK_EQ(B(field, 2 * 0x1C + 0x71), 1, "rejected lobe stays armed");
    FCK_EQ(out[1], 0x20, "output holds the offset without the centre");

    /* Flag 4 of the definition skips the facing test; dot 0 passes it. */
    B(record, 0x18) = 4;
    FCK_EQ(gTakeArmedLobePoint(field, out, targ), 1, "flag 4 skips the test");
    B(record, 0x18) = 0;
    B(field, 2 * 0x1C + 0x71) = 1;
    W(targ, 0x54) = 2000;
    FCK_EQ(gTakeArmedLobePoint(field, out, targ), 1, "perpendicular target passes");

    /* The scan covers lobe 11 and stops before a twelfth record. */
    B(field, 5 * 0x1C + 0x71) = 0;
    B(field, 11 * 0x1C + 0x71) = 1;
    FCK_EQ(gTakeArmedLobePoint(field, out, targ), 1, "last lobe");
    FCK_EQ(out[0], 1000, "zero offset yields the centre");
    B(field, 12 * 0x1C + 0x71) = 1;
    FCK_EQ(gTakeArmedLobePoint(field, out, targ), 0, "record 12 is out of range");
}

/* @leaf 8004ED18 source draws list entities with id > 0, byte +0x23, a model at +0x28 and neither 0x10 nor 0x20 set, forwarding the three arguments */
static void test_8004ED18(void)
{
    static s32 e[8][0x2C / 4];
    int i;

    LK_FUNC("func_8004ED18");
    for (i = 0; i < 8; i++) {
        W(e[i], 0) = i < 7 ? (s32)e[i + 1] : 0;
        W(e[i], 8) = i + 1;
        B(e[i], 0x23) = 1;
        W(e[i], 0x24) = ~0x30;
        W(e[i], 0x28) = 0x100;
    }
    W(e[1], 8) = 0;
    W(e[2], 8) = -1;
    B(e[3], 0x23) = 0;
    W(e[4], 0x24) = 0x10;
    W(e[5], 0x24) = 0x20;
    W(e[6], 0x28) = 0;
    gUnitListHead = e[0];
    reset_calls();
    gDrawMapRadarBlips(7, -8, 9);
    FCK_EQ(ncalls, 2, "six of eight filtered");
    expect(0, C_BLIP, (s32)e[0], 7, -8, 9);
    expect(1, C_BLIP, (s32)e[7], 7, -8, 9);
    gUnitListHead = 0;
    reset_calls();
    gDrawMapRadarBlips(1, 2, 3);
    FCK_EQ(ncalls, 0, "empty list");
}

int main(void)
{
    test_80028AB4();
    test_80028E58();
    test_800295E8();
    test_80021CB0();
    test_800236FC();
    test_8002385C();
    test_80022654();
    test_80048E28();
    test_800788B4();
    test_80078650();
    test_80078740();
    test_80078210();
    test_800778E4();
    test_80020C90();
    test_800833A8();
    test_800822CC();
    test_8004AB4C();
    test_80027E68();
    test_8007F128();
    test_8005CED4();
    test_8004ED18();
    return lk_done("leaf_queue_r8");
}
