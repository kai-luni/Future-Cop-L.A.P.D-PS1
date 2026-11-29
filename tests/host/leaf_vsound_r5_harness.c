/* Voice/stream sound-effect (platform) band, round 5: unchanged original MIPS
 * C under qemu-mipsel. Expectations are hand-derived from the unit bodies in
 * src/game/platform/ cited by each @leaf marker; they pin source behaviour on
 * synthetic fixtures, not retail parity. The five units under test are linked
 * unchanged; every external callee is a recording stand-in bound to its retail
 * label, and every D_ label is a harness-owned fixture that is set before the
 * check that reads it. The shared mocks/sound_mock.c cannot be linked here
 * because it carries a stand-in for func_80046C84 itself, which is a unit
 * under test in this suite.
 */
#include "leaf_kit.h"

/* ------------------------------------------------------------------ fixtures */

/* D_800A1880: the SE id table both triggers pass to the resolver. The units
 * only hand the pointer over; the resolver stand-in records it. */
u8 gSoundIdTable[0x82] __asm__("D_800A1880");
u32 gEffectId __asm__("D_8009FACC");
u8 gRegisterGuard __asm__("D_8009F69C");
u8 gBitFieldState __asm__("D_8009F6B8");
u8 gLatchFlag __asm__("D_8009F6C0");
s32 gPortraitStreamDeadline __asm__("D_8009F6C4");
s32 gStreamCommandState __asm__("D_8009F648");

/* ------------------------------------------------------- recording stand-ins */

static const char resolve_label[] = "func_80045494";
static const char play_label[] = "func_80046F9C";
static const char stop_label[] = "func_80023E84";
static const char stereo_label[] = "func_800451E0";
static const char mix_label[] = "func_8002283C";

/* Configured return values: an unconfigured stand-in answers 0. */
static s32 resolve_result;
static s32 play_result;
static s32 stereo_mode_result;

static s32 resolve_calls;
static s32 resolve_last_id, resolve_last_limit;
static u8 *resolve_last_table;

#define PLAY_LOG_MAX 8
static s32 play_calls;
static s32 play_args[PLAY_LOG_MAX][5];

/* Snapshot of the guarded globals at the moment func_80023E84 runs. */
static s32 stop_calls;
static u8 guard_at_stop, bitfield_at_stop;

s32 gResolveSoundRecordIndex(s32 id, u8 *table, s32 limit) __asm__("func_80045494");
s32 gResolveSoundRecordIndex(s32 id, u8 *table, s32 limit)
{
    fck_record(resolve_label, id, (s32)table, limit);
    resolve_calls++;
    resolve_last_id = id;
    resolve_last_table = table;
    resolve_last_limit = limit;
    return resolve_result;
}

s32 gPlaySpatialSoundBankSlot(s32 a0, s32 a1, u32 index, s32 a3, s32 a4) __asm__("func_80046F9C");
s32 gPlaySpatialSoundBankSlot(s32 a0, s32 a1, u32 index, s32 a3, s32 a4)
{
    if (play_calls < PLAY_LOG_MAX) {
        play_args[play_calls][0] = a0;
        play_args[play_calls][1] = a1;
        play_args[play_calls][2] = (s32)index;
        play_args[play_calls][3] = a3;
        play_args[play_calls][4] = a4;
    }
    play_calls++;
    fck_record(play_label, a0, a1, (s32)index);
    return play_result;
}

void stop_stream_voices(void) __asm__("func_80023E84");
void stop_stream_voices(void)
{
    stop_calls++;
    guard_at_stop = gRegisterGuard;
    bitfield_at_stop = gBitFieldState;
    fck_record(stop_label, 0, 0, 0);
}

s32 gGetStereoSoundMode(void) __asm__("func_800451E0");
s32 gGetStereoSoundMode(void)
{
    fck_record(stereo_label, 0, 0, 0);
    return stereo_mode_result;
}

void gApplyStreamChannelMix(s32 channel, s32 left, s32 right) __asm__("func_8002283C");
void gApplyStreamChannelMix(s32 channel, s32 left, s32 right)
{
    fck_record(mix_label, channel, left, right);
}

/* ------------------------------------------------------------ units under test */

extern s32 gPlayNonpositionalSoundEffect(s32 id, s32 arg1) __asm__("func_80046C84");
extern void gPlayPositionalSoundEffect(s32 id, s32 arg1, s32 arg2) __asm__("func_80047284");
extern void gPlayPendingSessionSoundEffect(void) __asm__("func_80049260");
extern void gStopPortraitStreamAndVoice(void) __asm__("func_80029DD8");
extern void gSetVagmAudioStreamVolume(s32 volume) __asm__("func_80024730");

static void reset_sound_log(void)
{
    fck_log_reset();
    resolve_calls = 0;
    resolve_result = 0xFF;
    resolve_last_id = -1;
    resolve_last_table = 0;
    resolve_last_limit = -1;
    play_calls = 0;
    play_result = 0;
    stereo_mode_result = 0;
    lk_fill(gSoundIdTable, 0xa5, sizeof(gSoundIdTable));
    gSoundIdTable[0x10] = 0x22;
    gSoundIdTable[0x46] = 0x33;
}

/* gPlayNonpositionalSoundEffect.c: resolve against D_800A1880 with limit
 * 0x45, 0xFF means no voice and returns 0, otherwise the voice starter is
 * called with (0, 0, slot, arg1, 1) and its result is the return value. */
static void test_play_nonpositional(void)
{
    s32 r;

    /* @leaf 80046C84 source gPlayNonpositionalSoundEffect.c: not-found slot 0xFF returns 0 and starts no voice; found slot forwards (0, 0, slot, arg1, 1) and returns the voice handle */
    LK_FUNC("func_80046C84");
    reset_sound_log();
    resolve_result = 0xFF;
    r = gPlayNonpositionalSoundEffect(0x10, 0x77);
    FCK_EQ(r, 0, "not found: returns 0");
    FCK_EQ(resolve_calls, 1, "not found: resolver called once");
    FCK_EQ(resolve_last_id, 0x10, "not found: id forwarded");
    FCK_CHECK(resolve_last_table == gSoundIdTable, "not found: table pointer is D_800A1880");
    FCK_EQ(resolve_last_limit, 0x45, "not found: limit is 0x45");
    FCK_EQ(play_calls, 0, "not found: voice starter not called");

    reset_sound_log();
    resolve_result = 0x22;
    play_result = 0x1234;
    r = gPlayNonpositionalSoundEffect(0x46, 0x99);
    {
        const char *order[] = {resolve_label, play_label};
        fck_expect_order(order, 2, "found: resolve precedes voice start");
    }
    FCK_EQ(r, 0x1234, "found: returns the voice handle");
    FCK_EQ(resolve_last_id, 0x46, "found: id forwarded");
    FCK_EQ(resolve_last_limit, 0x45, "found: limit is 0x45");
    FCK_EQ(play_calls, 1, "found: voice starter called once");
    FCK_EQ(play_args[0][0], 0, "found: arg0 is 0");
    FCK_EQ(play_args[0][1], 0, "found: arg1 is 0");
    FCK_EQ(play_args[0][2], 0x22, "found: resolved slot is arg2");
    FCK_EQ(play_args[0][3], 0x99, "found: caller arg1 is arg3");
    FCK_EQ(play_args[0][4], 1, "found: trailing mode word is 1");

    /* A found slot whose starter answers 0 returns 0, not 0xFF. */
    reset_sound_log();
    resolve_result = 5;
    play_result = 0;
    r = gPlayNonpositionalSoundEffect(0x10, -3);
    FCK_EQ(r, 0, "found with handle 0: returns 0");
    FCK_EQ(play_calls, 1, "found with handle 0: starter still called");
    FCK_EQ(play_args[0][2], 5, "found with handle 0: slot forwarded");
    FCK_EQ(play_args[0][3], -3, "found with handle 0: signed arg1 forwarded");
    FCK_EQ(play_args[0][4], 1, "found with handle 0: mode word still 1");
}

/* gPlayPositionalSoundEffect.c: same resolve, but the caller's arg1/arg2 are
 * forwarded as the voice starter's first two words, with mode words 0 and 1. */
static void test_play_positional(void)
{
    /* @leaf 80047284 source gPlayPositionalSoundEffect.c: 0xFF aborts without a voice; otherwise the starter gets (arg1, arg2, slot, 0, 1) */
    LK_FUNC("func_80047284");
    reset_sound_log();
    resolve_result = 0xFF;
    gPlayPositionalSoundEffect(0x20, 0x111, 0x222);
    FCK_EQ(resolve_calls, 1, "not found: resolver called once");
    FCK_EQ(resolve_last_id, 0x20, "not found: id forwarded");
    FCK_CHECK(resolve_last_table == gSoundIdTable, "not found: table pointer is D_800A1880");
    FCK_EQ(resolve_last_limit, 0x45, "not found: limit is 0x45");
    FCK_EQ(play_calls, 0, "not found: voice starter not called");

    reset_sound_log();
    resolve_result = 7;
    gPlayPositionalSoundEffect(0x20, 0x111, 0x222);
    {
        const char *order[] = {resolve_label, play_label};
        fck_expect_order(order, 2, "found: resolve precedes voice start");
    }
    FCK_EQ(play_calls, 1, "found: voice starter called once");
    FCK_EQ(play_args[0][0], 0x111, "found: arg1 is starter arg0");
    FCK_EQ(play_args[0][1], 0x222, "found: arg2 is starter arg1");
    FCK_EQ(play_args[0][2], 7, "found: resolved slot is arg2");
    FCK_EQ(play_args[0][3], 0, "found: arg3 is 0");
    FCK_EQ(play_args[0][4], 1, "found: trailing mode word is 1");

    reset_sound_log();
    resolve_result = 0x30;
    gPlayPositionalSoundEffect(0x01, -5, 0x7777);
    FCK_EQ(play_calls, 1, "second id: starter called once");
    FCK_EQ(resolve_last_id, 0x01, "second id: forwarded to resolver");
    FCK_EQ(play_args[0][0], -5, "second id: signed arg1 forwarded");
    FCK_EQ(play_args[0][1], 0x7777, "second id: arg2 forwarded");
    FCK_EQ(play_args[0][2], 0x30, "second id: slot forwarded");
    FCK_EQ(play_args[0][3], 0, "second id: arg3 is 0");
    FCK_EQ(play_args[0][4], 1, "second id: mode word is 1");
}

/* gPlayPendingSessionSoundEffect.c: a zero pending id is a no-op; an id below
 * 0x82 is played through the real func_80046C84 with parameter 0; any nonzero
 * id is cleared afterwards. */
static void test_play_pending_session(void)
{
    /* @leaf 80049260 source gPlayPendingSessionSoundEffect.c: zero id is a no-op, id < 0x82 plays via func_80046C84(id, 0), id >= 0x82 skips the call, every nonzero id is cleared */
    LK_FUNC("func_80049260");
    reset_sound_log();
    gEffectId = 0;
    gPlayPendingSessionSoundEffect();
    FCK_EQ(resolve_calls, 0, "zero id: resolver not called");
    FCK_EQ(play_calls, 0, "zero id: no voice started");
    FCK_EQ((s32)gEffectId, 0, "zero id: stays zero");

    /* 0x81 passes the < 0x82 gate and runs the real SE trigger chain. */
    reset_sound_log();
    resolve_result = 5;
    play_result = 9;
    gEffectId = 0x81;
    gPlayPendingSessionSoundEffect();
    FCK_EQ(resolve_calls, 1, "id 0x81: resolver called once");
    FCK_EQ(resolve_last_id, 0x81, "id 0x81: pending id forwarded");
    FCK_CHECK(resolve_last_table == gSoundIdTable, "id 0x81: table is D_800A1880");
    FCK_EQ(resolve_last_limit, 0x45, "id 0x81: limit is 0x45");
    FCK_EQ(play_calls, 1, "id 0x81: voice started through func_80046C84");
    FCK_EQ(play_args[0][0], 0, "id 0x81: starter arg0 is 0");
    FCK_EQ(play_args[0][1], 0, "id 0x81: starter arg1 is 0");
    FCK_EQ(play_args[0][2], 5, "id 0x81: resolved slot forwarded");
    FCK_EQ(play_args[0][3], 0, "id 0x81: parameter is 0");
    FCK_EQ(play_args[0][4], 1, "id 0x81: mode word is 1");
    FCK_EQ((s32)gEffectId, 0, "id 0x81: pending id consumed");

    /* 0x82 fails the < 0x82 gate: no call, but the request is still cleared. */
    reset_sound_log();
    gEffectId = 0x82;
    gPlayPendingSessionSoundEffect();
    FCK_EQ(resolve_calls, 0, "id 0x82: range gate skips resolver");
    FCK_EQ(play_calls, 0, "id 0x82: no voice started");
    FCK_EQ((s32)gEffectId, 0, "id 0x82: pending id still cleared");

    /* A small id works the same; with the resolver reporting not found, the
     * SE trigger returns 0 and still consumes the request. */
    reset_sound_log();
    resolve_result = 0xFF;
    gEffectId = 1;
    gPlayPendingSessionSoundEffect();
    FCK_EQ(resolve_calls, 1, "id 1: resolver called");
    FCK_EQ(resolve_last_id, 1, "id 1: forwarded");
    FCK_EQ(play_calls, 0, "id 1: not-found slot starts no voice");
    FCK_EQ((s32)gEffectId, 0, "id 1: pending id consumed");
}

/* gStopPortraitStreamAndVoice.c: only runs while the guard byte is 0; then it
 * sets the guard, stops the stream voices, clears the deadline and latch words
 * and rewrites the bitfield as (old & 0xDF) | 0x08. */
static void test_stop_portrait(void)
{
    /* @leaf 80029DD8 source gStopPortraitStreamAndVoice.c: guard-0 pass sets D_8009F69C, calls func_80023E84 once, clears D_8009F6C4/D_8009F6C0, rewrites D_8009F6B8 as (old & 0xDF) | 0x08; a set guard makes the whole body a no-op */
    LK_FUNC("func_80029DD8");
    fck_log_reset();
    stop_calls = 0;
    gRegisterGuard = 0;
    gBitFieldState = 0x35;
    gLatchFlag = 0x7f;
    gPortraitStreamDeadline = 0x1234;
    gStopPortraitStreamAndVoice();
    FCK_EQ((s32)gRegisterGuard, 1, "guard set before anything else");
    FCK_EQ(stop_calls, 1, "stream/voice stop called once");
    FCK_EQ((s32)guard_at_stop, 1, "stop sees the guard already set");
    FCK_EQ((s32)bitfield_at_stop, 0x35, "stop sees the old bitfield");
    FCK_EQ(gPortraitStreamDeadline, 0, "deadline word cleared");
    FCK_EQ((s32)gLatchFlag, 0, "latch byte cleared");
    FCK_EQ((s32)gBitFieldState, 0x1d, "bitfield is (0x35 & 0xDF) | 0x08");

    /* Second call is fully suppressed by the guard. */
    gStopPortraitStreamAndVoice();
    FCK_EQ(stop_calls, 1, "set guard: stop not called again");
    FCK_EQ((s32)gBitFieldState, 0x1d, "set guard: bitfield unchanged");
    FCK_EQ(gPortraitStreamDeadline, 0, "set guard: deadline unchanged");
    FCK_EQ((s32)gLatchFlag, 0, "set guard: latch unchanged");

    /* Bit 0x20 is cleared and 0x08 set even when both were already present;
     * a guard value other than 1 also suppresses the body. */
    fck_log_reset();
    stop_calls = 0;
    gRegisterGuard = 2;
    gBitFieldState = 0xaa;
    gLatchFlag = 6;
    gPortraitStreamDeadline = 5;
    gStopPortraitStreamAndVoice();
    FCK_EQ(stop_calls, 0, "guard 2: body skipped");
    FCK_EQ((s32)gRegisterGuard, 2, "guard 2: guard left alone");
    FCK_EQ((s32)gBitFieldState, 0xaa, "guard 2: bitfield left alone");
    FCK_EQ((s32)gLatchFlag, 6, "guard 2: latch left alone");
    FCK_EQ(gPortraitStreamDeadline, 5, "guard 2: deadline left alone");

    gRegisterGuard = 0;
    gBitFieldState = 0xff;
    gStopPortraitStreamAndVoice();
    FCK_EQ((s32)gBitFieldState, 0xdf, "bitfield 0xFF maps to 0xDF");
    gRegisterGuard = 0;
    gBitFieldState = 0x20;
    gStopPortraitStreamAndVoice();
    FCK_EQ((s32)gBitFieldState, 0x08, "bitfield 0x20 maps to 0x08");
}

/* gSetVagmAudioStreamVolume.c: a zero stream command state skips everything;
 * otherwise the stereo query picks the pan set: stereo (0, vol, 0) and
 * (1, vol, 0x7F), mono (0, vol, 0x40) and (1, vol, 0x40). */
static void test_set_vagm_volume(void)
{
    /* @leaf 80024730 source gSetVagmAudioStreamVolume.c: gStreamCommandState == 0 is a full no-op; nonzero queries func_800451E0 and mixes channels 0 and 1 with pans 0/0x7F in stereo or 0x40/0x40 in mono, volume forwarded unchanged */
    LK_FUNC("func_80024730");
    fck_log_reset();
    gStreamCommandState = 0;
    stereo_mode_result = 1;
    gSetVagmAudioStreamVolume(0x55);
    FCK_EQ(fck_calls_to(stereo_label), 0, "state 0: stereo mode not queried");
    FCK_EQ(fck_calls_to(mix_label), 0, "state 0: no channel mix");

    fck_log_reset();
    gStreamCommandState = 1;
    stereo_mode_result = 1;
    gSetVagmAudioStreamVolume(0x3000);
    {
        const char *order[] = {stereo_label, mix_label, mix_label};
        fck_expect_order(order, 3, "stereo: mode query precedes both mixes");
    }
    FCK_EQ(fck_call_n(mix_label, 0).a0, 0, "stereo: channel 0 mixed first");
    FCK_EQ(fck_call_n(mix_label, 0).a1, 0x3000, "stereo: channel 0 left is the volume");
    FCK_EQ(fck_call_n(mix_label, 0).a2, 0, "stereo: channel 0 right pan is 0");
    FCK_EQ(fck_call_n(mix_label, 1).a0, 1, "stereo: channel 1 mixed second");
    FCK_EQ(fck_call_n(mix_label, 1).a1, 0x3000, "stereo: channel 1 left is the volume");
    FCK_EQ(fck_call_n(mix_label, 1).a2, 0x7f, "stereo: channel 1 right pan is 0x7F");

    fck_log_reset();
    gStreamCommandState = 2;
    stereo_mode_result = 0;
    gSetVagmAudioStreamVolume(-1);
    {
        const char *order[] = {stereo_label, mix_label, mix_label};
        fck_expect_order(order, 3, "mono: mode query precedes both mixes");
    }
    FCK_EQ(fck_call_n(mix_label, 0).a0, 0, "mono: channel 0 mixed first");
    FCK_EQ(fck_call_n(mix_label, 0).a1, -1, "mono: signed volume forwarded unchanged");
    FCK_EQ(fck_call_n(mix_label, 0).a2, 0x40, "mono: channel 0 pan is 0x40");
    FCK_EQ(fck_call_n(mix_label, 1).a0, 1, "mono: channel 1 mixed second");
    FCK_EQ(fck_call_n(mix_label, 1).a1, -1, "mono: channel 1 volume forwarded");
    FCK_EQ(fck_call_n(mix_label, 1).a2, 0x40, "mono: channel 1 pan is 0x40");
}

int main(void)
{
    test_play_nonpositional();
    test_play_positional();
    test_play_pending_session();
    test_stop_portrait();
    test_set_vagm_volume();
    return lk_done("leaf_vsound_r5");
}
