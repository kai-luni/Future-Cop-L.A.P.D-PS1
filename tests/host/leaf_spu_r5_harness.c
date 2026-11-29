/* SPU transfer / audio-settings band leaf suite (round 5): five previously
 * uncovered units from src/game/, compiled unchanged with gcc 2.7.2 + maspsx
 * and run under qemu-mipsel.
 *
 * The units are linked as-is; every callee they call is a recording stand-in
 * bound to its retail label with __asm__("func_XXXXXXXX"), except the four
 * audio volume getters, which come from the shared mocks/sound_mock.c via the
 * @mock marker below. Expectations are literal values taken from the
 * units' own bodies (the 0x30 SPU control bits, the 0x01000200 DMA4 channel
 * word, the (arg2 << 16) | 0x10 block word, the transfer-hook state words,
 * the +0x04..+0x0B option-block packing, the two raw .word values, the bare
 * jr $ra of an empty callback), not from re-running a re-implementation.
 * Every D_ label is defined here and set before each check that reads it.
 */
#include "game/types.h"
#define FCK_TYPES_H
#include "leaf_kit.h"
/* @mock sound_mock */
/* func_800451E0/8004522C/80045288/800452C8 (the four audio getters) come from
 * the shared mock library; their return values are configured through
 * fcm_sound.music_volume/vagm_volume/voice_volume/stereo_mode. */
#include "sound_mock.h"

/* ============================================================================
 * Globals referenced by the units (all D_ labels defined by this harness)
 * ============================================================================
 */

/* 800973B4 gStartSpuReadDma: SPU register block view and DMA4 pointer cells. */
struct HardwareRegs {
    u8 pad[0x1A6];
    u16 field1A6;
    u16 field1A8;
    u16 field1AA;
};

static struct HardwareRegs s_hw;
static u32 s_dma_mem, s_dma_block, s_dma_ctrl;

volatile struct HardwareRegs *gSpuRegBasePtr __asm__("D_8009EEA4");
u32 *gDma4MemAddrPtr __asm__("D_8009EEA8");
u32 *gDma4BlockCtrlPtr __asm__("D_8009EEAC");
u32 *gDma4ChannelCtrlPtr __asm__("D_8009EEB0");
u32 gSetupGuard __asm__("D_8009EEF4");

/* 800211FC gInitSpuTransferHook: saved SPU transfer state and init flag. */
s32 gSavedSpuTransferCallback __asm__("D_8009F9AC");
s32 gSavedSpuTransferMode __asm__("D_8009FA14");
s32 gSlotIndexLimit __asm__("D_8009FA80");
s32 gSpuTransferWriteIndex __asm__("D_8009F998");
s32 gSpuTransferActive __asm__("D_8009FA34");
s32 gSpuTransferDispatching __asm__("D_8009FAD0");
s32 gInitDoneFlag __asm__("D_8009F9C8");

/* 80080A5C gPackAudioAndPadSettings: the two option bytes. */
u8 gPresetIndexPerPort __asm__("D_8009FA98");
u8 gPort2ControllerPresetIndex[4] __asm__("D_8009FA99");

/* ============================================================================
 * Recording stand-ins, each bound to the retail label it replaces
 * ============================================================================
 */

/* --- func_80097990 gSpuBusyWait / func_80097968 gSetSpuDmaReadTiming (800973B4) --- */
void mock_spu_busy_wait(void) __asm__("func_80097990");
void mock_spu_busy_wait(void)
{
    /* Snapshot the observable state so the check block can prove *when* the
     * hardware field and the guard were written relative to the wait. */
    fck_record("func_80097990", s_hw.field1A6, s_hw.field1AA, gSetupGuard);
}

void mock_spu_read_timing(void) __asm__("func_80097968");
void mock_spu_read_timing(void)
{
    fck_record("func_80097968", (s32)s_dma_mem, (s32)s_dma_block, gSetupGuard);
}

/* --- func_80098FB8 / func_80098F78 / func_80098F48 (800211FC) --- */
static s32 s_cb_ret, s_mode_ret;

s32 mock_set_transfer_callback(s32 callback) __asm__("func_80098FB8");
s32 mock_set_transfer_callback(s32 callback)
{
    fck_record("func_80098FB8", callback, 0, 0);
    return s_cb_ret;
}

s32 mock_get_transfer_mode(void) __asm__("func_80098F78");
s32 mock_get_transfer_mode(void)
{
    fck_record("func_80098F78", 0, 0, 0);
    return s_mode_ret;
}

void mock_set_transfer_mode(s32 value) __asm__("func_80098F48");
void mock_set_transfer_mode(s32 value)
{
    fck_record("func_80098F48", value, 0, 0);
}

/* The per-frame hook whose address gInitSpuTransferHook installs. */
void gPerFrameHook(void) __asm__("D_8002139C");
void gPerFrameHook(void)
{
}

/* --- func_8001EB2C gIsPadRumbleEnabled (80080A5C) --- */
static s32 s_rumble_ret[2];

s32 mock_pad_rumble(s32 port) __asm__("func_8001EB2C");
s32 mock_pad_rumble(s32 port)
{
    s32 ret = s_rumble_ret[port & 1];
    fck_record("func_8001EB2C", port, ret, 0);
    return ret;
}

/* ============================================================================
 * 1. 800973B4 - gStartSpuReadDma
 * ============================================================================
 */
extern void gStartSpuReadDma(u32 arg0, u32 arg1, u32 arg2) __asm__("func_800973B4");

static const char *kDmaOrder[] = {
    "func_80097990", "func_80097990", "func_80097968"
};

static void test_800973B4(void)
{
    /* @leaf 800973B4 source gStartSpuReadDma.c: u16 store of arg1 at +0x1A6, 0x30 OR-ed into +0x1AA between two busy waits, timing call, then DMA4 mem=arg0, block=(arg2<<16)|0x10, guard=1, channel=0x01000200 */
    LK_FUNC("func_800973B4");

    lk_fill(&s_hw, 0, sizeof(s_hw));
    s_hw.field1A6 = 0x1111;
    s_hw.field1A8 = 0x2222;
    s_hw.field1AA = 0x0005;
    gSpuRegBasePtr = &s_hw;
    s_dma_mem = 0xAAAAAAAA;
    s_dma_block = 0xBBBBBBBB;
    s_dma_ctrl = 0xCCCCCCCC;
    gDma4MemAddrPtr = &s_dma_mem;
    gDma4BlockCtrlPtr = &s_dma_block;
    gDma4ChannelCtrlPtr = &s_dma_ctrl;
    gSetupGuard = 0x77;
    fck_log_reset();

    gStartSpuReadDma(0x80123456, 0x12345678, 0x0000ABCD);

    FCK_EQ(s_hw.field1A6, 0x5678, "arg1 truncated to 16 bits at +0x1A6");
    FCK_EQ(s_hw.field1A8, 0x2222, "field +0x1A8 untouched");
    FCK_EQ(s_hw.field1AA, 0x0035, "0x30 OR-ed into +0x1AA");
    FCK_EQ(s_dma_mem, 0x80123456, "DMA4 memory address gets arg0 verbatim");
    FCK_EQ(s_dma_block, 0xABCD0010, "DMA4 block control is (arg2 << 16) | 0x10");
    FCK_EQ(gSetupGuard, 1, "setup guard set to 1");
    FCK_EQ(s_dma_ctrl, 0x01000200, "DMA4 channel control word 0x01000200");

    FCK_EQ(fck_calls_to("func_80097990"), 2, "busy wait called exactly twice");
    FCK_EQ(fck_calls_to("func_80097968"), 1, "read-timing setter called once");
    fck_expect_order(kDmaOrder, 3, "wait, wait, timing call order");
    FCK_EQ(fck_call_n("func_80097990", 0).a0, 0x5678,
           "first wait sees the +0x1A6 store already done");
    FCK_EQ(fck_call_n("func_80097990", 0).a1, 0x0005,
           "first wait runs before the 0x30 OR");
    FCK_EQ(fck_call_n("func_80097990", 1).a1, 0x0035,
           "second wait runs after the 0x30 OR");
    FCK_EQ(fck_call_n("func_80097968", 0).a0, 0xAAAAAAAA,
           "timing call runs before the DMA4 memory write");
    FCK_EQ(fck_call_n("func_80097968", 0).a1, 0xBBBBBBBB,
           "timing call runs before the DMA4 block write");
    FCK_EQ(fck_call_n("func_80097968", 0).a2, 0x77,
           "timing call runs before the guard write");

    /* Second start: the shift drops arg2's high half and the OR accumulates. */
    lk_fill(&s_hw, 0, sizeof(s_hw));
    s_hw.field1AA = 0x0100;
    gSpuRegBasePtr = &s_hw;
    s_dma_mem = 0xDDDDDDDD;
    s_dma_block = 0xEEEEEEEE;
    s_dma_ctrl = 0xFFFFFFFF;
    gDma4MemAddrPtr = &s_dma_mem;
    gDma4BlockCtrlPtr = &s_dma_block;
    gDma4ChannelCtrlPtr = &s_dma_ctrl;
    gSetupGuard = 9;
    fck_log_reset();

    gStartSpuReadDma(0x0000BEEF, 0xFFFF0000, 0xFFFF0001);

    FCK_EQ(s_hw.field1A6, 0, "arg1 0xFFFF0000 truncates to 0");
    FCK_EQ(s_hw.field1AA, 0x0130, "0x30 OR accumulates onto 0x0100");
    FCK_EQ(s_dma_mem, 0x0000BEEF, "second start writes arg0 again");
    FCK_EQ(s_dma_block, 0x00010010, "arg2<<16 drops the high half");
    FCK_EQ(gSetupGuard, 1, "guard rewritten to 1");
    FCK_EQ(s_dma_ctrl, 0x01000200, "channel word rewritten");
    FCK_EQ(fck_calls_to("func_80097990"), 2, "second start waits twice again");
}

/* ============================================================================
 * 2. 800211FC - gInitSpuTransferHook
 * ============================================================================
 */
extern void gInitSpuTransferHook(void) __asm__("func_800211FC");

static const char *kHookOrder[] = {
    "func_80098FB8", "func_80098F78", "func_80098F48"
};

static void test_800211FC(void)
{
    /* @leaf 800211FC source gInitSpuTransferHook.c: stores the callback/mode the SPU getters return, installs D_8002139C via func_80098FB8, sets mode 0, zeroes the four state words and sets the init flag */
    LK_FUNC("func_800211FC");

    gSavedSpuTransferCallback = 0x51;
    gSavedSpuTransferMode = 0x62;
    gSlotIndexLimit = 0x71;
    gSpuTransferWriteIndex = 0x82;
    gSpuTransferActive = 0x93;
    gSpuTransferDispatching = 0xA4;
    gInitDoneFlag = 0;
    s_cb_ret = 0x80021ABC;
    s_mode_ret = 3;
    fck_log_reset();

    gInitSpuTransferHook();

    fck_expect_order(kHookOrder, 3, "callback install, mode query, mode clear");
    FCK_EQ(fck_call_n("func_80098FB8", 0).a0, (s32)(u32)gPerFrameHook,
           "installs the per-frame hook D_8002139C");
    FCK_EQ(gSavedSpuTransferCallback, 0x80021ABC,
           "saved callback is the setter's return value");
    FCK_EQ(gSavedSpuTransferMode, 3, "saved mode is the getter's return value");
    FCK_EQ(fck_call_n("func_80098F48", 0).a0, 0, "transfer mode set to 0");
    FCK_EQ(gSlotIndexLimit, 0, "slot index limit cleared");
    FCK_EQ(gSpuTransferWriteIndex, 0, "transfer write index cleared");
    FCK_EQ(gSpuTransferActive, 0, "transfer active cleared");
    FCK_EQ(gSpuTransferDispatching, 0, "dispatch guard cleared");
    FCK_EQ(gInitDoneFlag, 1, "init done flag set to 1");

    /* A second init passes different getter results through unchanged. */
    gSavedSpuTransferCallback = 0;
    gSavedSpuTransferMode = 0;
    gSlotIndexLimit = 5;
    gSpuTransferWriteIndex = 6;
    gSpuTransferActive = 7;
    gSpuTransferDispatching = 8;
    gInitDoneFlag = 0;
    s_cb_ret = -1;
    s_mode_ret = -7;
    fck_log_reset();

    gInitSpuTransferHook();

    FCK_EQ(gSavedSpuTransferCallback, -1, "signed callback return stored as-is");
    FCK_EQ(gSavedSpuTransferMode, -7, "signed mode return stored as-is");
    FCK_EQ(fck_call_n("func_80098FB8", 0).a0, (s32)(u32)gPerFrameHook,
           "hook address installed again");
    FCK_EQ(fck_call_n("func_80098F48", 0).a0, 0, "mode cleared again");
    FCK_EQ(gSlotIndexLimit, 0, "state words cleared again");
    FCK_EQ(gSpuTransferWriteIndex, 0, "write index cleared again");
    FCK_EQ(gSpuTransferActive, 0, "active cleared again");
    FCK_EQ(gSpuTransferDispatching, 0, "dispatch guard cleared again");
    FCK_EQ(gInitDoneFlag, 1, "init flag set again");
}

/* ============================================================================
 * 3. 80080A5C - gPackAudioAndPadSettings
 * ============================================================================
 */
extern void gPackAudioAndPadSettings(u8 *arg0) __asm__("func_80080A5C");

static void test_80080A5C(void)
{
    u8 block[0x10];

    /* @leaf 80080A5C source gPackAudioAndPadSettings.c: music/VAGM/voice/stereo volumes into +0x04..+0x07, preset bytes into +0x08/+0x09, rumble flags of ports 0/1 into +0x0A/+0x0B, every other byte untouched */
    LK_FUNC("func_80080A5C");

    lk_fill(block, 0xA5, sizeof(block));
    fck_log_reset();
    fcm_sound_reset();
    fcm_sound.music_volume = 0x11;
    fcm_sound.vagm_volume = 0x22;
    fcm_sound.voice_volume = 0x33;
    fcm_sound.stereo_mode = 0x44;
    s_rumble_ret[0] = 0x1AA;
    s_rumble_ret[1] = 0x55;
    gPresetIndexPerPort = 3;
    gPort2ControllerPresetIndex[0] = 7;

    gPackAudioAndPadSettings(block);

    FCK_EQ(block[4], 0x11, "music volume at +0x04");
    FCK_EQ(block[5], 0x22, "VAGM volume at +0x05");
    FCK_EQ(block[6], 0x33, "voice volume at +0x06");
    FCK_EQ(block[7], 0x44, "stereo mode at +0x07");
    FCK_EQ(block[8], 3, "per-port preset index at +0x08");
    FCK_EQ(block[9], 7, "port-two preset byte at +0x09");
    FCK_EQ(block[0xA], 0xAA, "port 0 rumble flag truncated to a byte at +0x0A");
    FCK_EQ(block[0xB], 0x55, "port 1 rumble flag at +0x0B");
    FCK_CHECK(lk_all(block, 0, 4, 0xA5), "bytes +0x00..+0x03 untouched");
    FCK_CHECK(lk_all(block, 0xC, 0x10, 0xA5), "bytes +0x0C..+0x0F untouched");

    FCK_EQ(fcm_sound.call_count, 4, "exactly the four audio getters called");
    FCK_EQ(fcm_sound.call_kinds[0], FCM_SOUND_CALL_MUSIC_VOLUME,
           "music volume read first");
    FCK_EQ(fcm_sound.call_kinds[1], FCM_SOUND_CALL_VAGM_VOLUME,
           "VAGM volume read second");
    FCK_EQ(fcm_sound.call_kinds[2], FCM_SOUND_CALL_VOICE_VOLUME,
           "voice volume read third");
    FCK_EQ(fcm_sound.call_kinds[3], FCM_SOUND_CALL_STEREO_MODE,
           "stereo mode read last");
    FCK_EQ(fck_calls_to("func_8001EB2C"), 2, "rumble queried for both ports");
    FCK_EQ(fck_call_n("func_8001EB2C", 0).a0, 0, "port 0 queried first");
    FCK_EQ(fck_call_n("func_8001EB2C", 1).a0, 1, "port 1 queried second");

    /* Second pack: values above 0xFF truncate to the low byte. */
    lk_fill(block, 0x5C, sizeof(block));
    fck_log_reset();
    fcm_sound_reset();
    fcm_sound.music_volume = 0x1AB;
    fcm_sound.vagm_volume = -1;
    fcm_sound.voice_volume = 0x100;
    fcm_sound.stereo_mode = 0x7F;
    s_rumble_ret[0] = 0;
    s_rumble_ret[1] = 0x1FF;
    gPresetIndexPerPort = 0xC3;
    gPort2ControllerPresetIndex[0] = 0x9D;

    gPackAudioAndPadSettings(block);

    FCK_EQ(block[4], 0xAB, "music volume truncated to low byte");
    FCK_EQ(block[5], 0xFF, "-1 volume truncates to 0xFF");
    FCK_EQ(block[6], 0, "0x100 voice volume truncates to 0");
    FCK_EQ(block[7], 0x7F, "stereo mode byte");
    FCK_EQ(block[8], 0xC3, "preset index byte");
    FCK_EQ(block[9], 0x9D, "port-two preset byte");
    FCK_EQ(block[0xA], 0, "port 0 rumble 0");
    FCK_EQ(block[0xB], 0xFF, "port 1 rumble 0x1FF truncates to 0xFF");
    FCK_CHECK(lk_all(block, 0, 4, 0x5C), "header bytes untouched again");
    FCK_CHECK(lk_all(block, 0xC, 0x10, 0x5C), "tail bytes untouched again");
}

/* ============================================================================
 * 4. 80095870 - func_80095870 (handwritten raw words)
 * ============================================================================
 */
extern const u32 func_80095870_words[] __asm__("func_80095870");

static void test_80095870(void)
{
    /* @leaf 80095870 source func_80095870.c: handwritten entry emitting exactly the raw words 0x19097350 (blez $t0, +0x7350) and 0x004162B3 with reordering disabled */
    LK_FUNC("func_80095870");

    FCK_EQ((s32)func_80095870_words[0], (s32)0x19097350,
           "first emitted word is 0x19097350");
    FCK_EQ((s32)func_80095870_words[1], (s32)0x004162B3,
           "second emitted word is 0x004162B3");
    FCK_CHECK(((u32)func_80095870_words & 3) == 0, "entry is word aligned");
    /* 0x19097350 bit-decodes as BLEZ (opcode 6) on $t0 (rs 8), offset 0x7350. */
    FCK_EQ(func_80095870_words[0] >> 26, 6, "first word opcode is BLEZ");
    FCK_EQ((func_80095870_words[0] >> 21) & 0x1F, 8, "first word branches on $t0");
    FCK_EQ(func_80095870_words[0] & 0xFFFF, 0x7350, "first word branch offset 0x7350");
}

/* ============================================================================
 * 5. 8001C60C - gNoOpCdReadCompletion
 * ============================================================================
 */
extern void gNoOpCdReadCompletion(void) __asm__("func_8001C60C");
extern const u32 gNoOpCdReadCompletion_code[] __asm__("func_8001C60C");

static void test_8001C60C(void)
{
    u8 canary[0x20];

    /* @leaf 8001C60C source gNoOpCdReadCompletion.c: empty body compiles to a bare jr $ra (nop delay slot); calling it writes nothing and calls nothing */
    LK_FUNC("func_8001C60C");

    FCK_EQ((s32)gNoOpCdReadCompletion_code[0], 0x03E00008,
           "body is a single jr $ra");
    FCK_EQ((s32)gNoOpCdReadCompletion_code[1], 0,
           "delay slot is a nop");

    lk_fill(canary, 0x5C, sizeof(canary));
    lk_fill(&s_hw, 0xA7, sizeof(s_hw));
    gSetupGuard = 0x1234;
    gInitDoneFlag = 0x5678;
    fck_log_reset();

    gNoOpCdReadCompletion();

    FCK_CHECK(lk_all(canary, 0, sizeof(canary), 0x5C),
              "callback writes no memory");
    FCK_CHECK(lk_all(&s_hw, 0, sizeof(s_hw), 0xA7),
              "callback leaves the SPU register view alone");
    FCK_EQ(gSetupGuard, 0x1234, "guard global unchanged");
    FCK_EQ(gInitDoneFlag, 0x5678, "init flag unchanged");
    FCK_EQ(fck_log_count, 0, "callback invokes no callee");
}

int main(void)
{
    test_800973B4();
    test_800211FC();
    test_80080A5C();
    test_80095870();
    test_8001C60C();
    return lk_done("leaf_spu_r5");
}
