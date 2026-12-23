/* Round 8 entity/gameplay band: 17 unchanged original units under
 * qemu-mipsel. Callers and callees of the same band are linked together, so
 * the world reset really retires, sweeps and frees, the deferred update really
 * refreshes the spawn slots, and the map cell probe really runs the four-cell
 * mask. Only callees outside the band are recording stand-ins, each bound to
 * its retail label.
 *
 * Expectations are worked by hand from the unit bodies ("source" evidence):
 * they pin the current behaviour, not a documented intent. Entity blocks are
 * raw word buffers read through offset accessors.
 */
/* @link 8002A5B4 */
/* @link 8002B1AC */
/* @link 8003B5AC */
/* @link 8003B65C */
/* @link 8003BF50 */
#include "leaf_kit.h"

#define W(p, o) (*(s32 *)((u8 *)(p) + (o)))
#define H(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define UH(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define B(p, o) (*((u8 *)(p) + (o)))

/* ------------------------------------------------------------ D_ fixtures */

/* gListHeads and gPlayerEntities carry one guard entry behind the retail
 * length, so a loop that runs one step too far becomes visible. */
s32 gMessageConeFlag __asm__("D_8009F324");
u8 gConeTestFlag __asm__("D_8009F328");
u8 gBandTestFlag __asm__("D_8009F329");
s16 gShadowThreshold __asm__("D_8009F710");
s16 gDamageConeAxisX __asm__("D_8009F718");
s16 gConeTestDirZ __asm__("D_8009F71C");

s32 gCommandListHead[8] __asm__("D_800A8F90");
u8 gBatchSpawnActive __asm__("D_8009F31C");
void *gSlotSpawnDescs[4] __asm__("D_800A0C70");
void *gListHeads[8] __asm__("D_800A1070");
void *gDeferredSpawnList __asm__("D_8009F30C");

void *gUnitListHead __asm__("D_8009FA40");
void *gListTailBranch __asm__("D_8009FA88");
s32 gEntityIdCounter __asm__("D_8009F7A0");
void *gPlayerEntities[3] __asm__("D_8009FA58");

u8 gWasSuspended __asm__("D_8009F680");
s32 gFrameDelta __asm__("D_8009F9FC");
s32 gScreenState __asm__("D_8009FA00");
s32 gScreenResetFlag __asm__("D_8009FA70");
void *gGameSession __asm__("D_8009FA94");

/* -------------------------------------------------------- units under test */

extern void gApplyBandedRadialDamage(s32, s32, s32, s32, s32, s32) __asm__("func_800413EC");
extern void gApplyConeContactDamage(s32, s32, s32, s32, s32 *, s32, s32) __asm__("func_80041428");
extern void gProcessType26StateCommands(void *) __asm__("func_8002B4B4");
extern s32 gApplyRotatingPropProximityEffect(void *, void *) __asm__("func_8002FF6C");
extern void gProcessCellCollisionPairs(void *) __asm__("func_800623FC");
extern void gProcessAdjacentCellCollisionPairs(void *, void *) __asm__("func_80062504");
extern void gProcessDeferredEntityUpdates(void) __asm__("func_8004CE04");
extern void gRefreshEntitySlotSpawns(void *, u16) __asm__("func_8003BAE4");
extern void gRetireOwnedSpawnSlots(s32) __asm__("func_8003B6A4");
extern void gSweepRetiredEntities(void) __asm__("func_8004D598");
extern void gRetireAndFreeAllEntities(void) __asm__("func_8004CCDC");
extern void gRetireEntity(void *) __asm__("func_8004D958");
extern void gRunEntityScript(void *) __asm__("func_8004DEE0");
extern void gWriteCellEventValue(void *, void *) __asm__("func_8005C048");
extern s32 gBuildFourCellVisibilityMask(u16 *, s32, s16 *) __asm__("func_8006411C");
typedef struct { s16 x, y, z; } Vec;
extern s32 gProbeMapCellVisibility(void *, Vec) __asm__("func_8006429C");
extern void gAdvanceGameplayScreenCountdown(void) __asm__("func_80027D9C");

/* ---------------------------------------------------- one ordered call log */

enum {
    C_BLAST = 1, C_CMD26, C_RESUPPLY, C_PAIR, C_CALLBACK, C_UPDATE, C_SPAWN,
    C_RETIRE_SLOT, C_FREE, C_UNIT_RETIRED, C_SCRIPT, C_STOP_SOUND, C_ROTATE,
    C_FRUSTUM, C_STREAM, C_ANIM_SOUND, C_ASSETS
};

#define LOG_MAX 64
struct Call { s32 id, a, b, c, d, e, snap; };
static struct Call calls[LOG_MAX];
static int ncalls;

static void add(s32 id, s32 a, s32 b, s32 c, s32 d, s32 e, s32 snap)
{
    struct Call *p;
    if (ncalls >= LOG_MAX) {
        FCK_CHECK(0, "call log overflow");
        return;
    }
    p = &calls[ncalls++];
    p->id = id;
    p->a = a; p->b = b; p->c = c; p->d = d; p->e = e;
    p->snap = snap;
}

static void reset_calls(void)
{
    lk_fill(calls, 0, sizeof(calls));
    ncalls = 0;
}

/* Compare one log entry in full; `snap` is what the stand-in saw in globals. */
static void expect(int i, s32 id, s32 a, s32 b, s32 c, s32 d, s32 e, s32 snap)
{
    FCK_CHECK(i < ncalls, "expected call is present");
    FCK_EQ(calls[i].id, id, "callee");
    FCK_EQ(calls[i].a, a, "callee argument 0");
    FCK_EQ(calls[i].b, b, "callee argument 1");
    FCK_EQ(calls[i].c, c, "callee argument 2");
    FCK_EQ(calls[i].d, d, "callee argument 3");
    FCK_EQ(calls[i].e, e, "callee argument 4");
    FCK_EQ(calls[i].snap, snap, "state visible to the callee");
}

/* --------------------------------------------------- recording stand-ins */

void rec_blast(s32 a, s32 b, s32 c, s32 d) __asm__("func_800410BC");
void rec_blast(s32 a, s32 b, s32 c, s32 d)
{
    add(C_BLAST, a, b, c, d, gMessageConeFlag, gConeTestFlag << 8 | gBandTestFlag);
}

void rec_cmd26(void *self, s32 arg, s32 zero) __asm__("func_8002B1DC");
void rec_cmd26(void *self, s32 arg, s32 zero)
{
    add(C_CMD26, (s32)self, arg, zero, 0, 0, B(self, 0x15F));
}

void rec_resupply(void *o, s32 a, s32 b, u8 *c, u8 *d) __asm__("func_8002FC90");
void rec_resupply(void *o, s32 a, s32 b, u8 *c, u8 *d)
{
    add(C_RESUPPLY, (s32)o, a, b, (s32)c, (s32)d, 0);
}

void rec_pair(void *a, void *b, s32 flags) __asm__("func_800620D8");
void rec_pair(void *a, void *b, s32 flags)
{
    add(C_PAIR, (s32)a, (s32)b, flags, 0, 0, 0);
}

static s32 spawn_result;
s32 rec_spawn(void *o, u8 col, s32 a, s32 row, s32 b) __asm__("func_800402DC");
s32 rec_spawn(void *o, u8 col, s32 a, s32 row, s32 b)
{
    add(C_SPAWN, (s32)o, col, a, row, b, gBatchSpawnActive);
    return spawn_result;
}

void rec_retire_slot(void *o) __asm__("func_8003CA80");
void rec_retire_slot(void *o) { add(C_RETIRE_SLOT, (s32)o, 0, 0, 0, 0, 0); }

/* The freed block is poisoned: a unit that reads it afterwards goes astray. */
void rec_free(void *p) __asm__("func_800181D4");
void rec_free(void *p)
{
    add(C_FREE, (s32)p, 0, 0, 0, 0, (s32)gUnitListHead);
    lk_fill(p, 0xEE, 12);
}

void rec_unit_retired(void *e) __asm__("func_80061020");
void rec_unit_retired(void *e) { add(C_UNIT_RETIRED, (s32)e, 0, 0, 0, 0, 0); }

s32 rec_script(void *s, s32 a, s32 b, void *e) __asm__("func_80069D68");
s32 rec_script(void *s, s32 a, s32 b, void *e)
{
    add(C_SCRIPT, (s32)s, a, b, (s32)e, 0, W(e, 8));
    return 0;
}

void rec_stop_sound(s32 id, s32 index) __asm__("func_800457B8");
void rec_stop_sound(s32 id, s32 index) { add(C_STOP_SOUND, id, index, 0, 0, 0, 0); }

void rec_stream(void) __asm__("func_80029C34");
void rec_stream(void) { add(C_STREAM, 0, 0, 0, 0, 0, gScreenResetFlag); }

void rec_anim_sound(s32 id, void *o) __asm__("func_80047088");
void rec_anim_sound(s32 id, void *o) { add(C_ANIM_SOUND, id, (s32)o, 0, 0, 0, 0); }

void rec_assets(void) __asm__("func_80024EC8");
void rec_assets(void) { add(C_ASSETS, 0, 0, 0, 0, 0, gScreenState); }

/* Projection stand-in: negates y, so the frustum stand-in can only see the
 * expected point when the unit forwards the transformed vector. `rotate_miss`
 * is a bit mask over the call index. */
static s32 rotate_calls, rotate_miss;
s32 rec_rotate(s16 *in, s16 *out) __asm__("func_800640D8");
s32 rec_rotate(s16 *in, s16 *out)
{
    out[0] = in[0];
    out[1] = -in[1];
    out[2] = in[2];
    add(C_ROTATE, in[0], in[1], in[2], 0, 0, 0);
    return (rotate_miss >> rotate_calls++) & 1;
}

/* Visibility per bounds record: the fixtures give record k the margin k + 1. */
static u8 visible[32];
s32 rec_frustum(s16 *p, s32 margin) __asm__("func_80063FF8");
s32 rec_frustum(s16 *p, s32 margin)
{
    add(C_FRUSTUM, p[0], p[1], p[2], margin, 0, 0);
    return visible[((margin >> 4) - 1) & 31];
}

/* Entity message handler (+4) and collision approval callback (+4). */
static s32 rec_update(s32 msg, void *e, s32 a, s32 b)
{
    add(C_UPDATE, msg, (s32)e, a, b, 0, (s32)gUnitListHead);
    return 0;
}

static void *deny_self;     /* this object rejects every pair */
static void *clear_partner; /* this object drops its partner's 0x800000 flag */
static s32 rec_callback(s32 event, void *self, void *other, s32 zero)
{
    add(C_CALLBACK, event, (s32)self, (s32)other, zero, 0, 0);
    if (self == clear_partner) W(other, 0x24) &= ~0x800000;
    return self != deny_self;
}

/* ------------------------------------------------------------ area damage */

/* @leaf 800413EC source publishes context and (u8)(mode | 1) for the blast only, forwards args 0,1,2,4 */
static void test_800413EC(void)
{
    LK_FUNC("func_800413EC");
    gMessageConeFlag = 0x55;
    gBandTestFlag = 0x66;
    gConeTestFlag = 0;
    reset_calls();
    gApplyBandedRadialDamage(11, -22, 33, 0x1234, 44, 0x106);
    FCK_EQ(ncalls, 1, "one blast");
    /* 0x106 | 1 = 0x107, stored as a byte. */
    expect(0, C_BLAST, 11, -22, 33, 44, 0x1234, 0x07);
    FCK_EQ(gMessageConeFlag, 0, "context cleared after the blast");
    FCK_EQ(gBandTestFlag, 0, "band byte cleared after the blast");

    reset_calls();
    gApplyBandedRadialDamage(1, 2, 3, 0, 4, 0);
    expect(0, C_BLAST, 1, 2, 3, 4, 0, 0x01);
}

/* @leaf 80041428 source publishes height/x/z arithmetically shifted by 4 and truncated to s16, the cone byte only during the blast */
static void test_80041428(void)
{
    static s32 pos[3];

    LK_FUNC("func_80041428");
    pos[0] = -0x12345;   /* floor(-74565 / 16) = -4661 */
    pos[1] = 0x7777;     /* y is not consumed */
    pos[2] = 0x123450;   /* 0x12345 -> low half 0x2345 */
    gBandTestFlag = 0;
    gConeTestFlag = 9;
    reset_calls();
    gApplyConeContactDamage(5, 6, 7, 0x4321, pos, 0x7F, -8);
    FCK_EQ(ncalls, 1, "one blast");
    expect(0, C_BLAST, 5, 6, 7, -8, 0x4321, 0x100);
    FCK_EQ(gShadowThreshold, 7, "height >> 4");
    FCK_EQ(gDamageConeAxisX, -4661, "x shift rounds towards minus infinity");
    FCK_EQ(gConeTestDirZ, 0x2345, "z truncated to 16 bits");
    FCK_EQ(gConeTestFlag, 0, "cone byte cleared");
    FCK_EQ(gMessageConeFlag, 0, "context cleared");
}

/* ------------------------------------------------- type-26 command queue */

static void set_cmd(void *o, int i, int op, int arg)
{
    B(o, 0x0C + i * 2) = op;
    B(o, 0x0D + i * 2) = arg;
}

/* @leaf 8002B4B4 source consumes 0x5A/0x5B through the real queue compaction, skips other opcodes, stops at opcode 0 */
static void test_8002B4B4(void)
{
    static s32 o[0x164 / 4];

    LK_FUNC("func_8002B4B4");
    lk_fill(o, 0, sizeof(o));
    set_cmd(o, 0, 0x5A, 3);
    set_cmd(o, 1, 0x11, 9);
    set_cmd(o, 2, 0x5B, 0);
    set_cmd(o, 3, 0x5A, 7);
    B(o, 0x160) = 0x01;
    UH(o, 0x10C) = 5;
    UH(o, 0x10E) = 1;
    UH(o, 0x158) = 40;
    reset_calls();
    gProcessType26StateCommands(o);
    FCK_EQ(ncalls, 2, "both 0x5A commands dispatched");
    expect(0, C_CMD26, (s32)o, 3, 0, 0, 0, 3);
    expect(1, C_CMD26, (s32)o, 7, 0, 0, 0, 7);
    FCK_EQ(B(o, 0x15F), 7, "state holds the last argument");
    FCK_EQ(B(o, 0x160), 0xFF, "0x5B with argument 0 sets bits 1..7");
    FCK_EQ(UH(o, 0x10C), 40, "countdown source synced");
    FCK_EQ(UH(o, 0x10E), 40, "countdown reloaded");
    FCK_EQ(B(o, 0x0C), 0x11, "foreign opcode moves to slot 0");
    FCK_EQ(B(o, 0x0D), 9, "foreign argument moves along");
    FCK_EQ(B(o, 0x0E), 0, "queue ends after the foreign opcode");

    /* A non-zero argument only clears bit 0 and leaves the countdown alone. */
    lk_fill(o, 0, sizeof(o));
    set_cmd(o, 0, 0x5B, 2);
    B(o, 0x160) = 0xFF;
    UH(o, 0x10E) = 1;
    UH(o, 0x158) = 40;
    reset_calls();
    gProcessType26StateCommands(o);
    FCK_EQ(ncalls, 0, "0x5B dispatches nothing");
    FCK_EQ(B(o, 0x160), 0xFE, "bit 0 cleared");
    FCK_EQ(UH(o, 0x10E), 1, "countdown untouched");
    FCK_EQ(B(o, 0x0C), 0, "command consumed");

    /* Opcode 0 terminates: the 0x5A behind it stays queued. */
    lk_fill(o, 0, sizeof(o));
    set_cmd(o, 1, 0x5A, 6);
    B(o, 0x15F) = 2;
    reset_calls();
    gProcessType26StateCommands(o);
    FCK_EQ(ncalls, 0, "nothing runs behind a terminator");
    FCK_EQ(B(o, 0x15F), 2, "state untouched");
    FCK_EQ(B(o, 0x0E), 0x5A, "command still queued");

    /* Four foreign opcodes fill the queue: the walk still ends. */
    set_cmd(o, 0, 1, 1);
    set_cmd(o, 1, 2, 2);
    set_cmd(o, 2, 3, 3);
    set_cmd(o, 3, 4, 4);
    set_cmd(o, 4, 0x5A, 5);      /* behind the queue: not a command */
    gProcessType26StateCommands(o);
    FCK_EQ(ncalls, 0, "foreign opcodes are not dispatched");
    FCK_EQ(W(o, 0x0C), 0x02020101, "slots 0 and 1 kept");
    FCK_EQ(W(o, 0x10), 0x04040303, "slots 2 and 3 kept");
}

/* ------------------------------------------------------------- proximity */

static s32 prop[0xD8 / 4], target[0xD8 / 4], proxy[0xD8 / 4];

static void place(s32 dx, s32 dy, s32 dz)
{
    W(target, 0x50) = 1000 - dx;
    W(target, 0x54) = 2000 - dy;
    W(target, 0x58) = 3000 - dz;
}

/* @leaf 8002FF6C source strict per-axis box test, type-0x12 proxy dereference, type-1 gate, optional real self-retire */
static void test_8002FF6C(void)
{
    LK_FUNC("func_8002FF6C");
    lk_fill(prop, 0, sizeof(prop));
    lk_fill(target, 0, sizeof(target));
    lk_fill(proxy, 0, sizeof(proxy));
    W(prop, 8) = 77;
    W(prop, 0x50) = 1000;
    W(prop, 0x54) = 2000;
    W(prop, 0x58) = 3000;
    W(prop, 0xB4) = 10;
    W(prop, 0xB8) = 20;
    W(prop, 0xBC) = 30;
    W(prop, 0xC8) = 0x40;
    B(target, 0x16) = 1;

    place(9, -19, 29);
    reset_calls();
    FCK_EQ(gApplyRotatingPropProximityEffect(prop, target), 0, "returns 0 on a hit");
    FCK_EQ(ncalls, 1, "inside on all axes: one effect");
    expect(0, C_RESUPPLY, (s32)target, 0x40, -1, (s32)prop + 0xD0, (s32)prop + 0xCC, 0);
    FCK_EQ(W(prop, 8), 77, "prop survives without the retire flag");

    /* The extent itself is outside, on either side and on every axis. */
    reset_calls();
    place(10, 0, 0);
    gApplyRotatingPropProximityEffect(prop, target);
    place(-10, 0, 0);
    gApplyRotatingPropProximityEffect(prop, target);
    place(0, 20, 0);
    gApplyRotatingPropProximityEffect(prop, target);
    place(0, 0, -30);
    gApplyRotatingPropProximityEffect(prop, target);
    FCK_EQ(ncalls, 0, "a delta equal to the extent misses");

    /* Other types are ignored even at distance 0. */
    place(0, 0, 0);
    B(target, 0x16) = 2;
    gApplyRotatingPropProximityEffect(prop, target);
    FCK_EQ(ncalls, 0, "only type 1 is affected");

    /* A type-0x12 proxy stands for the entity behind +0xB4. */
    B(target, 0x16) = 1;
    B(proxy, 0x16) = 0x12;
    W(proxy, 0xB4) = (s32)target;
    W(prop, 0xC8) = 0x2000040;
    gApplyRotatingPropProximityEffect(prop, proxy);
    FCK_EQ(ncalls, 1, "proxy hit applies one effect");
    expect(0, C_RESUPPLY, (s32)target, 0x2000040, -1, (s32)prop + 0xD0, (s32)prop + 0xCC, 0);
    FCK_EQ(W(prop, 8), 0, "flag 0x2000000 retires the prop");
}

/* -------------------------------------------------------- collision pairs */

struct Link { void *object; struct Link *next; };
static s32 obj[4][0x28 / 4];

static void init_objects(s32 f0, s32 f1, s32 f2, s32 f3)
{
    int i;
    s32 f[4];
    f[0] = f0; f[1] = f1; f[2] = f2; f[3] = f3;
    lk_fill(obj, 0, sizeof(obj));
    for (i = 0; i < 4; i++) {
        W(obj[i], 4) = (s32)rec_callback;
        W(obj[i], 0x24) = f[i];
    }
    deny_self = 0;
    clear_partner = 0;
    reset_calls();
}

#define O(i) ((s32)obj[i])

/* @leaf 800623FC source each unordered pair once, combined mask 0x2200, both 0x800000 owners must approve in order */
static void test_800623FC(void)
{
    static struct Link n[3];

    LK_FUNC("func_800623FC");
    n[0].object = obj[0]; n[0].next = &n[1];
    n[1].object = obj[1]; n[1].next = &n[2];
    n[2].object = obj[2]; n[2].next = 0;

    /* Object 0 carries the mask, 1 and 2 do not: pair (1,2) is filtered. */
    init_objects(0x200, 0x1, 0x4, 0);
    gProcessCellCollisionPairs(&n[0]);
    FCK_EQ(ncalls, 2, "two of three pairs pass");
    expect(0, C_PAIR, O(0), O(1), 0x201, 0, 0, 0);
    expect(1, C_PAIR, O(0), O(2), 0x204, 0, 0, 0);

    /* The other mask bit, carried by the last object only. */
    init_objects(0, 0, 0x2000, 0);
    gProcessCellCollisionPairs(&n[0]);
    FCK_EQ(ncalls, 2, "pairs with the last object pass");
    expect(0, C_PAIR, O(0), O(2), 0x2000, 0, 0, 0);
    expect(1, C_PAIR, O(1), O(2), 0x2000, 0, 0, 0);

    /* Callbacks: first the left object, then the right one, then the test. */
    init_objects(0x800200, 0x800000, 0, 0);
    gProcessCellCollisionPairs(&n[0]);
    FCK_EQ(ncalls, 5, "pair (0,1) asks both, (0,2) asks one, (1,2) is masked out");
    expect(0, C_CALLBACK, 10, O(0), O(1), 0, 0, 0);
    expect(1, C_CALLBACK, 10, O(1), O(0), 0, 0, 0);
    expect(2, C_PAIR, O(0), O(1), 0x800200, 0, 0, 0);
    expect(3, C_CALLBACK, 10, O(0), O(2), 0, 0, 0);
    expect(4, C_PAIR, O(0), O(2), 0x800200, 0, 0, 0);

    /* The left veto skips the right callback; the right veto skips the test. */
    init_objects(0x800200, 0x800000, 0, 0);
    deny_self = obj[0];
    gProcessCellCollisionPairs(&n[0]);
    FCK_EQ(ncalls, 2, "left veto ends both of its pairs");
    expect(0, C_CALLBACK, 10, O(0), O(1), 0, 0, 0);
    expect(1, C_CALLBACK, 10, O(0), O(2), 0, 0, 0);
    init_objects(0x200, 0x800000, 0, 0);
    deny_self = obj[1];
    gProcessCellCollisionPairs(&n[0]);
    FCK_EQ(ncalls, 2, "right veto suppresses only its pair");
    expect(0, C_CALLBACK, 10, O(1), O(0), 0, 0, 0);
    expect(1, C_PAIR, O(0), O(2), 0x200, 0, 0, 0);

    /* The right flags are re-read after the left callback, but the combined
     * word handed on is the one computed before it. */
    init_objects(0x800200, 0x800000, 0, 0);
    clear_partner = obj[0];
    n[1].next = 0;
    gProcessCellCollisionPairs(&n[0]);
    FCK_EQ(ncalls, 2, "partner no longer asks for approval");
    expect(0, C_CALLBACK, 10, O(0), O(1), 0, 0, 0);
    expect(1, C_PAIR, O(0), O(1), 0x800200, 0, 0, 0);

    /* A single object has no pair. */
    init_objects(0x2200, 0, 0, 0);
    n[0].next = 0;
    gProcessCellCollisionPairs(&n[0]);
    FCK_EQ(ncalls, 0, "single object");
}

/* @leaf 80062504 source full first x second product in list order with the same mask and approval rules */
static void test_80062504(void)
{
    static struct Link a[2], b[2];

    LK_FUNC("func_80062504");
    a[0].object = obj[0]; a[0].next = &a[1];
    a[1].object = obj[1]; a[1].next = 0;
    b[0].object = obj[2]; b[0].next = &b[1];
    b[1].object = obj[3]; b[1].next = 0;

    init_objects(0x200, 0x2000, 0x1, 0x2);
    gProcessAdjacentCellCollisionPairs(&a[0], &b[0]);
    FCK_EQ(ncalls, 4, "every cross pair");
    expect(0, C_PAIR, O(0), O(2), 0x201, 0, 0, 0);
    expect(1, C_PAIR, O(0), O(3), 0x202, 0, 0, 0);
    expect(2, C_PAIR, O(1), O(2), 0x2001, 0, 0, 0);
    expect(3, C_PAIR, O(1), O(3), 0x2002, 0, 0, 0);

    /* Pairs inside one list never appear, even when both carry the mask. */
    init_objects(0x2200, 0x2200, 0, 0);
    a[1].next = 0;
    gProcessAdjacentCellCollisionPairs(&a[1], &b[1]);
    FCK_EQ(ncalls, 1, "one by one");
    expect(0, C_PAIR, O(1), O(3), 0x2200, 0, 0, 0);

    /* Nothing carries the mask: callbacks are not even asked. */
    init_objects(0x800000, 0, 0x800000, 0);
    gProcessAdjacentCellCollisionPairs(&a[0], &b[0]);
    FCK_EQ(ncalls, 0, "mask is tested before the callbacks");

    /* Approval order and vetoes. */
    init_objects(0x800200, 0, 0x800000, 0);
    gProcessAdjacentCellCollisionPairs(&a[0], &b[0]);
    FCK_EQ(ncalls, 5, "object 1 has no masked pair");
    expect(0, C_CALLBACK, 10, O(0), O(2), 0, 0, 0);
    expect(1, C_CALLBACK, 10, O(2), O(0), 0, 0, 0);
    expect(2, C_PAIR, O(0), O(2), 0x800200, 0, 0, 0);
    expect(3, C_CALLBACK, 10, O(0), O(3), 0, 0, 0);
    expect(4, C_PAIR, O(0), O(3), 0x800200, 0, 0, 0);
    init_objects(0x800200, 0, 0x800000, 0);
    deny_self = obj[2];
    gProcessAdjacentCellCollisionPairs(&a[0], &b[0]);
    FCK_EQ(ncalls, 4, "right veto drops one pair");
    expect(2, C_CALLBACK, 10, O(0), O(3), 0, 0, 0);
    expect(3, C_PAIR, O(0), O(3), 0x800200, 0, 0, 0);
}

/* ------------------------------------------------------ slot spawn refresh */

static s32 ent[4][0xD0 / 4];
/* Four selector bytes, then five {unused, mode 2, mode 1, mode 0} records
 * and a sixth one the units must never reach. */
static u8 spawn_desc[4 + 6 * 4];

static void init_spawn(void)
{
    int i, j;
    lk_fill(ent, 0, sizeof(ent));
    lk_fill(gListHeads, 0, sizeof(gListHeads));
    gDeferredSpawnList = 0;
    gSlotSpawnDescs[0] = 0;
    gSlotSpawnDescs[1] = 0;
    gSlotSpawnDescs[2] = spawn_desc;
    gSlotSpawnDescs[3] = 0;
    for (i = 0; i < 6; i++)
        for (j = 0; j < 4; j++)
            spawn_desc[4 + i * 4 + j] = 0x10 * (i + 1) + j;
    for (i = 0; i < 4; i++) {
        W(ent[i], 4) = (s32)rec_update;
        W(ent[i], 8) = i + 1;
        B(ent[i], 0x16) = 1;       /* kind 1: spawn bank 1 */
        H(ent[i], 0x1C) = 100;     /* 100 of 400: first quarter, mode 0 */
        H(ent[i], 0x1E) = 400;
        B(ent[i], 0x20) = 2;
    }
    spawn_result = 0;
    gBatchSpawnActive = 0;
    reset_calls();
}

#define E(i) ((s32)ent[i])

/* @leaf 8003BAE4 source one spawn per requested slot at the health quarter's column, slot-0 fallback, batch flag raised only while spawning */
static void test_8003BAE4(void)
{
    LK_FUNC("func_8003BAE4");

    /* Slots 0, 2 and 4; bit 5 is beyond the five slots. */
    init_spawn();
    gRefreshEntitySlotSpawns(ent[0], 0x35);
    FCK_EQ(ncalls, 3, "three requested slots");
    expect(0, C_SPAWN, E(0), 0x13, 0, 1, 0, 1);
    expect(1, C_SPAWN, E(0), 0x33, 0, 1, 0, 1);
    expect(2, C_SPAWN, E(0), 0x53, 0, 1, 0, 1);
    FCK_EQ(gBatchSpawnActive, 0, "batch flag dropped");

    /* Second and third quarter pick the other columns; kind 0 has bank 0. */
    init_spawn();
    B(ent[0], 0x16) = 0;
    H(ent[0], 0x1C) = 101;
    gRefreshEntitySlotSpawns(ent[0], 2);
    H(ent[0], 0x1C) = 200;
    gRefreshEntitySlotSpawns(ent[0], 2);
    FCK_EQ(ncalls, 2, "one spawn per call");
    expect(0, C_SPAWN, E(0), 0x22, 0, 0, 0, 1);
    expect(1, C_SPAWN, E(0), 0x21, 0, 0, 0, 1);

    /* Last quarter: nothing spawns and the batch flag is not written. */
    init_spawn();
    H(ent[0], 0x1C) = 300;
    gBatchSpawnActive = 7;
    gRefreshEntitySlotSpawns(ent[0], 0x1F);
    FCK_EQ(ncalls, 0, "no spawn at three quarters");
    FCK_EQ(gBatchSpawnActive, 7, "early return leaves the flag");

    /* No requested slot, or only empty ones: slot 0 is the fallback. */
    init_spawn();
    gRefreshEntitySlotSpawns(ent[0], 0);
    spawn_desc[4 + 3 * 4 + 3] = 0;
    gRefreshEntitySlotSpawns(ent[0], 8);
    FCK_EQ(ncalls, 2, "both calls fall back once");
    expect(0, C_SPAWN, E(0), 0x13, 0, 1, 0, 1);
    expect(1, C_SPAWN, E(0), 0x13, 0, 1, 0, 1);

    /* A descriptor without a table spawns nothing at all. */
    init_spawn();
    B(ent[0], 0x20) = 1;
    gBatchSpawnActive = 7;
    gRefreshEntitySlotSpawns(ent[0], 1);
    FCK_EQ(ncalls, 0, "no descriptor");
    FCK_EQ(gBatchSpawnActive, 0, "the flag is still cycled");
}

/* @leaf 8003B6A4 source retires flagged slots of the owner over seven lists, treats dead owners as owner 0, unlinks its deferred spawns */
static void test_8003B6A4(void)
{
    static s32 node[6][0x20 / 4];
    static s32 owner_live[0x3C / 4], owner_dead[0x3C / 4];
    static s32 def[4][0x14 / 4];
    int i;

    LK_FUNC("func_8003B6A4");
    init_spawn();
    lk_fill(node, 0, sizeof(node));
    lk_fill(owner_live, 0, sizeof(owner_live));
    lk_fill(owner_dead, 0, sizeof(owner_dead));
    W(owner_live, 4) = E(0);
    W(owner_dead, 4) = E(0);
    B(owner_dead, 0x38) = 1;
    for (i = 0; i < 6; i++) {
        B(node[i], 0x10) = 4;
        W(node[i], 0x1C) = (s32)owner_live;
    }
    /* First list: own slot, own slot without bit 2, slot of a dead owner. */
    gListHeads[0] = node[0];
    W(node[0], 0) = (s32)node[1];
    W(node[1], 0) = (s32)node[2];
    B(node[1], 0x10) = 0xFB;
    W(node[2], 0x1C) = (s32)owner_dead;
    /* Last list: ownerless slot, own slot. */
    gListHeads[6] = node[3];
    W(node[3], 0) = (s32)node[4];
    W(node[3], 0x1C) = 0;
    gListHeads[7] = node[5];     /* guard: there is no eighth list */

    gRetireOwnedSpawnSlots(E(0));
    FCK_EQ(ncalls, 2, "two live flagged slots of the owner");
    expect(0, C_RETIRE_SLOT, (s32)node[0], 0, 0, 0, 0, 0);
    expect(1, C_RETIRE_SLOT, (s32)node[4], 0, 0, 0, 0, 0);

    reset_calls();
    gRetireOwnedSpawnSlots(E(1));
    FCK_EQ(ncalls, 0, "another owner matches nothing");

    gRetireOwnedSpawnSlots(0);
    FCK_EQ(ncalls, 2, "owner 0 collects dead-owner and ownerless slots");
    expect(0, C_RETIRE_SLOT, (s32)node[2], 0, 0, 0, 0, 0);
    expect(1, C_RETIRE_SLOT, (s32)node[3], 0, 0, 0, 0, 0);

    /* Deferred spawns: head, middle and tail removal around one foreigner. */
    lk_fill(gListHeads, 0, sizeof(gListHeads));
    lk_fill(def, 0, sizeof(def));
    for (i = 0; i < 4; i++) {
        W(def[i], 0) = i < 3 ? (s32)def[i + 1] : 0;
        W(def[i], 0x10) = E(0);
    }
    W(def[1], 0x10) = E(1);
    gDeferredSpawnList = def[0];
    gUnitListHead = 0;
    reset_calls();
    gRetireOwnedSpawnSlots(E(0));
    FCK_EQ(ncalls, 3, "three owned deferred spawns freed");
    expect(0, C_FREE, (s32)def[0], 0, 0, 0, 0, 0);
    expect(1, C_FREE, (s32)def[2], 0, 0, 0, 0, 0);
    expect(2, C_FREE, (s32)def[3], 0, 0, 0, 0, 0);
    FCK_EQ((s32)gDeferredSpawnList, (s32)def[1], "foreign spawn becomes the head");
    FCK_EQ(W(def[1], 0), 0, "and the only element");
}

/* @leaf 8004CE04 source id <= 0 skipped, negative health gets message 4, else flag 0x4000 is consumed into a real slot refresh with slots 1..4 */
static void test_8004CE04(void)
{
    LK_FUNC("func_8004CE04");
    init_spawn();
    gUnitListHead = 0;
    gCommandListHead[0] = 4;
    gCommandListHead[1] = 0;
    gCommandListHead[2] = E(0);
    gCommandListHead[3] = E(1);
    gCommandListHead[4] = E(2);
    gCommandListHead[5] = E(3);
    /* 0: retired. 1: dead with a pending refresh. 2: refresh. 3: idle. */
    W(ent[0], 8) = 0;
    W(ent[0], 0x24) = 0x4000;
    H(ent[1], 0x1C) = -1;
    W(ent[1], 0x24) = 0x4000;
    W(ent[2], 0x24) = 0x4005;
    B(ent[2], 0x19) = 0x57;      /* >> 3 = 0x0A: slots 1 and 3 */
    W(ent[3], 0x24) = 0x8000;
    B(ent[3], 0x19) = 0xFF;
    gProcessDeferredEntityUpdates();
    FCK_EQ(ncalls, 3, "one message and two spawns");
    expect(0, C_UPDATE, 4, E(1), 0, 0, 0, 0);
    expect(1, C_SPAWN, E(2), 0x23, 0, 1, 0, 1);
    expect(2, C_SPAWN, E(2), 0x43, 0, 1, 0, 1);
    FCK_EQ(W(ent[0], 0x24), 0x4000, "retired entity keeps the flag");
    FCK_EQ(W(ent[1], 0x24), 0x4000, "dead entity keeps the flag");
    FCK_EQ(W(ent[2], 0x24), 0x5, "only bit 0x4000 consumed");

    /* The mask 0x1E drops slot 0: all bits set request slots 1..4 only. */
    init_spawn();
    gCommandListHead[0] = 1;
    W(ent[0], 0x24) = 0x4000;
    B(ent[0], 0x19) = 0xFF;
    gProcessDeferredEntityUpdates();
    FCK_EQ(ncalls, 4, "four slots; entries behind the count are ignored");
    expect(0, C_SPAWN, E(0), 0x23, 0, 1, 0, 1);
    expect(3, C_SPAWN, E(0), 0x53, 0, 1, 0, 1);

    gCommandListHead[0] = 0;
    reset_calls();
    gProcessDeferredEntityUpdates();
    FCK_EQ(ncalls, 0, "empty table");
}

/* ------------------------------------------------------- entity lifecycle */

static void init_list(int count)
{
    int i;
    lk_fill(ent, 0, sizeof(ent));
    for (i = 0; i < count; i++) {
        W(ent[i], 0) = i + 1 < count ? (s32)ent[i + 1] : 0;
        W(ent[i], 4) = (s32)rec_update;
        W(ent[i], 8) = i + 1;
    }
    gUnitListHead = count ? ent[0] : 0;
    gListTailBranch = count ? ent[count - 1] : 0;
    reset_calls();
}

/* @leaf 8004D598 source id-0 entities get message 5, are unlinked and freed; the tail moves only when the last node goes */
static void test_8004D598(void)
{
    LK_FUNC("func_8004D598");

    /* Two adjacent retirees in the middle, the second one a tracked unit. */
    init_list(4);
    W(ent[1], 8) = 0;
    W(ent[2], 8) = 0;
    W(ent[2], 0x24) = 0x10000000;
    gSweepRetiredEntities();
    FCK_EQ(ncalls, 5, "two teardowns, two frees, one unit notice");
    expect(0, C_UPDATE, 5, E(1), 0, 0, 0, E(0));
    expect(1, C_FREE, E(1), 0, 0, 0, 0, E(0));
    expect(2, C_UNIT_RETIRED, E(2), 0, 0, 0, 0, 0);
    expect(3, C_UPDATE, 5, E(2), 0, 0, 0, E(0));
    expect(4, C_FREE, E(2), 0, 0, 0, 0, E(0));
    FCK_EQ((s32)gUnitListHead, E(0), "head kept");
    FCK_EQ(W(ent[0], 0), E(3), "neighbours joined");
    FCK_EQ((s32)gListTailBranch, E(3), "tail kept");

    /* Head removal publishes the new head before the block is freed. */
    init_list(2);
    W(ent[0], 8) = 0;
    gSweepRetiredEntities();
    FCK_EQ(ncalls, 2, "one teardown and one free");
    expect(1, C_FREE, E(0), 0, 0, 0, 0, E(1));
    FCK_EQ((s32)gUnitListHead, E(1), "head moved");
    FCK_EQ((s32)gListTailBranch, E(1), "tail unchanged");

    /* Tail removal moves the tail back to the survivor. */
    init_list(2);
    W(ent[1], 8) = 0;
    gSweepRetiredEntities();
    FCK_EQ((s32)gUnitListHead, E(0), "head unchanged");
    FCK_EQ(W(ent[0], 0), 0, "survivor ends the list");
    FCK_EQ((s32)gListTailBranch, E(0), "tail moved back");

    /* Last entity: both ends become null. A negative id is not retired. */
    init_list(1);
    W(ent[0], 8) = 0;
    gSweepRetiredEntities();
    FCK_EQ((s32)gUnitListHead, 0, "list empty");
    FCK_EQ((s32)gListTailBranch, 0, "tail cleared");
    init_list(1);
    W(ent[0], 8) = -1;
    gSweepRetiredEntities();
    FCK_EQ(ncalls, 0, "id -1 stays");
    FCK_EQ((s32)gUnitListHead, E(0), "id -1 stays linked");
}

/* @leaf 8004D958 source script runs before the id is cleared with the inverted 0x4000000 bit, 0x8000000 mutes it, 0x400000 stops the signed sound slot */
static void test_8004D958(void)
{
    LK_FUNC("func_8004D958");
    init_list(1);
    W(ent[0], 0x98) = 0x5000;
    W(ent[0], 0x24) = 0x400000;
    B(ent[0], 0x22) = 0xFE;
    gRetireEntity(ent[0]);
    FCK_EQ(ncalls, 2, "script and sound stop");
    expect(0, C_SCRIPT, 0x5000, 1, -1, E(0), 0, 1);
    expect(1, C_STOP_SOUND, 1, -2, 0, 0, 0, 0);
    FCK_EQ(W(ent[0], 8), 0, "id cleared");

    reset_calls();
    gRetireEntity(ent[0]);
    FCK_EQ(ncalls, 0, "second retirement is a no-op");

    init_list(1);
    W(ent[0], 0x98) = 0x5000;
    W(ent[0], 0x24) = 0x4000000;
    gRetireEntity(ent[0]);
    FCK_EQ(ncalls, 1, "script only");
    expect(0, C_SCRIPT, 0x5000, 0, -1, E(0), 0, 1);

    init_list(1);
    W(ent[0], 0x98) = 0x5000;
    W(ent[0], 0x24) = 0x8000000;
    gRetireEntity(ent[0]);
    FCK_EQ(ncalls, 0, "0x8000000 mutes the script");
    FCK_EQ(W(ent[0], 8), 0, "id still cleared");

    init_list(1);
    gRetireEntity(ent[0]);
    FCK_EQ(ncalls, 0, "no script, no call");
    FCK_EQ(W(ent[0], 8), 0, "id cleared without a script");
}

/* @leaf 8004CCDC source flags and retires every live entity, sweeps all of them through the real sweep, clears id counter and both player slots */
static void test_8004CCDC(void)
{
    LK_FUNC("func_8004CCDC");
    init_list(3);
    W(ent[0], 0x98) = 0x5000;
    W(ent[1], 0x98) = 0x6000;
    W(ent[1], 8) = 0;            /* already retired: its script stays silent */
    W(ent[2], 0x98) = 0x7000;
    gEntityIdCounter = 99;
    gPlayerEntities[0] = ent[0];
    gPlayerEntities[1] = ent[2];
    gRetireAndFreeAllEntities();
    FCK_EQ(ncalls, 8, "two scripts, then three teardown/free pairs");
    expect(0, C_SCRIPT, 0x5000, 0, -1, E(0), 0, 1);
    expect(1, C_SCRIPT, 0x7000, 0, -1, E(2), 0, 3);
    expect(2, C_UPDATE, 5, E(0), 0, 0, 0, E(0));
    expect(3, C_FREE, E(0), 0, 0, 0, 0, E(1));
    expect(5, C_FREE, E(1), 0, 0, 0, 0, E(2));
    expect(7, C_FREE, E(2), 0, 0, 0, 0, 0);
    FCK_EQ(W(ent[0], 0x24), 0x4000000, "live entity flagged");
    FCK_EQ(W(ent[1], 0x24), 0, "retired entity not flagged");
    FCK_EQ((s32)gUnitListHead, 0, "list empty");
    FCK_EQ((s32)gListTailBranch, 0, "tail cleared");
    FCK_EQ(gEntityIdCounter, 0, "id counter restarted");
    FCK_EQ((s32)gPlayerEntities[0], 0, "player 1 cleared");
    FCK_EQ((s32)gPlayerEntities[1], 0, "player 2 cleared");
}

/* @leaf 8004DEE0 source runs a non-empty script at +0x9C with the dead flag taken from the sign of the health word */
static void test_8004DEE0(void)
{
    static u8 script[4];

    LK_FUNC("func_8004DEE0");
    init_list(1);
    gRunEntityScript(ent[0]);
    FCK_EQ(ncalls, 0, "null script");
    W(ent[0], 0x9C) = (s32)script;
    script[0] = 0;
    gRunEntityScript(ent[0]);
    FCK_EQ(ncalls, 0, "empty script");
    script[0] = 0x80;
    H(ent[0], 0x1C) = 0;
    gRunEntityScript(ent[0]);
    H(ent[0], 0x1C) = -1;
    gRunEntityScript(ent[0]);
    FCK_EQ(ncalls, 2, "one run per call");
    expect(0, C_SCRIPT, (s32)script, 0, -1, E(0), 0, 1);
    expect(1, C_SCRIPT, (s32)script, 1, -1, E(0), 0, 1);
}

/* @leaf 8005C048 source spawns at the event column with the real spawn bank, writes the event halfword only into a kind-0x5C definition */
static void test_8005C048(void)
{
    static s32 result[0x24 / 4], def[0x34 / 4], event[4];

    LK_FUNC("func_8005C048");
    init_spawn();
    lk_fill(def, 0xA5, sizeof(def));
    W(result, 0x20) = (s32)def;
    B(def, 4) = 0x5C;
    UH(event, 0) = 0xBEEF;
    B(event, 0xF) = 0xC3;
    spawn_result = (s32)result;
    gWriteCellEventValue(ent[0], event);
    FCK_EQ(ncalls, 1, "one spawn");
    expect(0, C_SPAWN, E(0), 0xC3, 0, 1, 0, 0);
    FCK_EQ(UH(def, 0x2E), 0xBEEF, "value written");
    FCK_CHECK(lk_all(def, 5, 0x2E, 0xA5) && lk_all(def, 0x30, 0x34, 0xA5),
              "neighbouring bytes untouched");

    B(def, 4) = 0x5D;
    UH(event, 0) = 0x1111;
    gWriteCellEventValue(ent[0], event);
    FCK_EQ(UH(def, 0x2E), 0xBEEF, "other kinds are not written");

    spawn_result = 0;
    gWriteCellEventValue(ent[0], event);
    FCK_EQ(ncalls, 3, "a failed spawn is still attempted");
}

/* -------------------------------------------------------- cell visibility */

/* Bounds record k holds {margin k + 1, y offset 10 * k}. */
static s32 cell_owner[0x3D0 / 4];
#define CELL_DATA ((s16 *)((u8 *)cell_owner + 0x374))

static void init_cell(void)
{
    int k;
    for (k = 0; k <= 20; k++) {
        CELL_DATA[k * 2] = k + 1;
        CELL_DATA[k * 2 + 1] = 10 * k;
    }
    lk_fill(visible, 0, sizeof(visible));
    rotate_calls = 0;
    rotate_miss = 0;
    reset_calls();
}

/* @leaf 8006411C source probes the four sub-cell centres in order 1,2,4,3 with their own y offset and margin << 4, one mask bit per record */
static void test_8006411C(void)
{
    static u16 base[3];

    LK_FUNC("func_8006411C");
    base[0] = 0x100;
    base[1] = 0x200;
    base[2] = 0x300;

    init_cell();
    lk_fill(visible, 1, sizeof(visible));
    FCK_EQ(gBuildFourCellVisibilityMask(base, 0x1000, CELL_DATA), 0x1E, "all four cells");
    FCK_EQ(ncalls, 8, "one projection and one frustum test per cell");
    expect(0, C_ROTATE, 0x900, 0x20A, 0xB00, 0, 0, 0);
    expect(1, C_FRUSTUM, 0x900, -0x20A, 0xB00, 0x20, 0, 0);
    expect(2, C_ROTATE, 0x900, 0x214, 0x1B00, 0, 0, 0);
    expect(3, C_FRUSTUM, 0x900, -0x214, 0x1B00, 0x30, 0, 0);
    expect(4, C_ROTATE, 0x1900, 0x228, 0x1B00, 0, 0, 0);
    expect(5, C_FRUSTUM, 0x1900, -0x228, 0x1B00, 0x50, 0, 0);
    expect(6, C_ROTATE, 0x1900, 0x21E, 0xB00, 0, 0, 0);
    expect(7, C_FRUSTUM, 0x1900, -0x21E, 0xB00, 0x40, 0, 0);

    /* One visible record at a time isolates its bit. */
    init_cell();
    visible[1] = 1;
    FCK_EQ(gBuildFourCellVisibilityMask(base, 0x1000, CELL_DATA), 1 << 1, "record 1");
    init_cell();
    visible[2] = 1;
    FCK_EQ(gBuildFourCellVisibilityMask(base, 0x1000, CELL_DATA), 1 << 2, "record 2");
    init_cell();
    visible[3] = 1;
    FCK_EQ(gBuildFourCellVisibilityMask(base, 0x1000, CELL_DATA), 1 << 3, "record 3");
    init_cell();
    visible[4] = 1;
    FCK_EQ(gBuildFourCellVisibilityMask(base, 0x1000, CELL_DATA), 1 << 4, "record 4");

    /* A failed projection drops the cell without a frustum test. */
    init_cell();
    lk_fill(visible, 1, sizeof(visible));
    rotate_miss = 0x5;           /* first and third probe: records 1 and 4 */
    FCK_EQ(gBuildFourCellVisibilityMask(base, 0x1000, CELL_DATA), 0x0C, "records 2 and 3");
    FCK_EQ(ncalls, 6, "two frustum tests skipped");
}

/* @leaf 8006429C source coarse test, then the real four-cell mask, then one refinement per visible cell at half step; cells without a visible sub-cell are dropped */
static void test_8006429C(void)
{
    Vec p;

    LK_FUNC("func_8006429C");
    p.x = 0x100;
    p.y = 0x200;
    p.z = 0x300;

    /* Coarse miss: one projection, one test, nothing else. */
    init_cell();
    CELL_DATA[1] = 7;
    FCK_EQ(gProbeMapCellVisibility(cell_owner, p), 0, "outside");
    FCK_EQ(ncalls, 2, "coarse test only");
    expect(0, C_ROTATE, 0x1100, 0x207, 0x1300, 0, 0, 0);
    expect(1, C_FRUSTUM, 0x1100, -0x207, 0x1300, 0x10, 0, 0);

    /* Everything visible: 1 + base mask + four refinements of 0x1E. */
    init_cell();
    lk_fill(visible, 1, sizeof(visible));
    FCK_EQ(gProbeMapCellVisibility(cell_owner, p), 0x1FFFFF, "all bits");
    FCK_EQ(ncalls, 2 + 5 * 8, "coarse, base and four refinements");
    /* First probe of each refinement: its cell origin plus 0x400. */
    expect(10, C_ROTATE, 0x500, 0x200 + 50, 0x700, 0, 0, 0);
    expect(18, C_ROTATE, 0x500, 0x200 + 90, 0x1700, 0, 0, 0);
    expect(26, C_ROTATE, 0x1500, 0x200 + 170, 0x1700, 0, 0, 0);
    expect(34, C_ROTATE, 0x1500, 0x200 + 130, 0x700, 0, 0, 0);

    /* Cells 1 and 3 are visible, only cell 3 keeps a sub-cell (record 13). */
    init_cell();
    visible[0] = visible[1] = visible[3] = visible[13] = 1;
    FCK_EQ(gProbeMapCellVisibility(cell_owner, p), 0x2009, "cell 1 dropped, cell 3 kept");
    FCK_EQ(ncalls, 2 + 3 * 8, "two refinements");

    /* The same for cells 2 and 4 with records 12 and 20. */
    init_cell();
    visible[0] = visible[2] = visible[4] = visible[12] = 1;
    FCK_EQ(gProbeMapCellVisibility(cell_owner, p), 0x1005, "cell 4 dropped, cell 2 kept");
    init_cell();
    visible[0] = visible[2] = visible[4] = visible[20] = 1;
    FCK_EQ(gProbeMapCellVisibility(cell_owner, p), 0x100011, "cell 2 dropped, cell 4 kept");

    /* No cell survives: the coarse bit is dropped too. */
    init_cell();
    visible[0] = visible[1] = 1;
    FCK_EQ(gProbeMapCellVisibility(cell_owner, p), 0, "no surviving cell");
    init_cell();
    visible[0] = 1;
    FCK_EQ(gProbeMapCellVisibility(cell_owner, p), 0, "coarse hit alone");
}

/* -------------------------------------------------------- screen countdown */

/* @leaf 80027D9C source countdown only in unsuspended state 4, expiry selects 0x0B or (session +0x5C == 1) sound 0x27 per present player and 0x0D; assets always run last */
static void test_80027D9C(void)
{
    static s32 session[0x60 / 4];

    LK_FUNC("func_80027D9C");
    gGameSession = session;
    W(session, 0x5C) = 0;
    gFrameDelta = 5;

    gWasSuspended = 1;
    gScreenState = 4;
    gScreenResetFlag = 3;
    reset_calls();
    gAdvanceGameplayScreenCountdown();
    FCK_EQ(ncalls, 1, "suspended: assets only");
    expect(0, C_ASSETS, 0, 0, 0, 0, 0, 4);
    FCK_EQ(gScreenResetFlag, 3, "suspended: countdown frozen");

    gWasSuspended = 0;
    gScreenState = 3;
    reset_calls();
    gAdvanceGameplayScreenCountdown();
    FCK_EQ(ncalls, 1, "other state: assets only");
    FCK_EQ(gScreenResetFlag, 3, "other state: countdown frozen");

    /* Not started (0 and -1): the stream queue still runs. */
    gScreenState = 4;
    gScreenResetFlag = 0;
    reset_calls();
    gAdvanceGameplayScreenCountdown();
    FCK_EQ(ncalls, 2, "idle countdown");
    expect(0, C_STREAM, 0, 0, 0, 0, 0, 0);
    FCK_EQ(gScreenResetFlag, 0, "zero is not decremented");
    FCK_EQ(gScreenState, 4, "zero does not expire");

    gScreenResetFlag = 6;
    gAdvanceGameplayScreenCountdown();
    FCK_EQ(gScreenResetFlag, 1, "one frame subtracted");
    FCK_EQ(gScreenState, 4, "still running");

    /* Reaching exactly zero expires. */
    gScreenResetFlag = 5;
    reset_calls();
    gAdvanceGameplayScreenCountdown();
    FCK_EQ(gScreenResetFlag, -1, "expired marker");
    FCK_EQ(gScreenState, 0xB, "normal transition");
    FCK_EQ(ncalls, 2, "no player sounds");
    expect(1, C_ASSETS, 0, 0, 0, 0, 0, 0xB);

    W(session, 0x5C) = 1;
    gScreenState = 4;
    gScreenResetFlag = 1;
    gPlayerEntities[0] = ent[0];
    gPlayerEntities[1] = ent[1];
    gPlayerEntities[2] = ent[2]; /* guard: there is no third player */
    reset_calls();
    gAdvanceGameplayScreenCountdown();
    FCK_EQ(ncalls, 4, "stream, two sounds, assets");
    expect(1, C_ANIM_SOUND, 0x27, E(0), 0, 0, 0, 0);
    expect(2, C_ANIM_SOUND, 0x27, E(1), 0, 0, 0, 0);
    expect(3, C_ASSETS, 0, 0, 0, 0, 0, 0xD);
    FCK_EQ(gScreenResetFlag, -1, "expired marker in session mode 1");

    /* A missing first player does not hide the second. */
    gScreenState = 4;
    gScreenResetFlag = 1;
    gPlayerEntities[0] = 0;
    reset_calls();
    gAdvanceGameplayScreenCountdown();
    FCK_EQ(ncalls, 3, "one present player");
    expect(1, C_ANIM_SOUND, 0x27, E(1), 0, 0, 0, 0);
}

int main(void)
{
    test_800413EC();
    test_80041428();
    test_8002B4B4();
    test_8002FF6C();
    test_800623FC();
    test_80062504();
    test_8003BAE4();
    test_8003B6A4();
    test_8004CE04();
    test_8004D598();
    test_8004D958();
    test_8004CCDC();
    test_8004DEE0();
    test_8005C048();
    test_8006411C();
    test_8006429C();
    test_80027D9C();
    return lk_done("leaf_entity_r8");
}
