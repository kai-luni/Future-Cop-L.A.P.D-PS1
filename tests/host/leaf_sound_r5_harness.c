/* QEMU checks of unchanged game units using synthetic fixtures. Expectations
 * come from the cited C bodies; they pin source behavior, not retail parity.
 *
 * Round 5, sound channel mixing (boot/front-end) band:
 *   800222CC  gSetSoundChannelMix
 *   80021F3C  gQueueSoundChannelShutdown
 *   80021DAC  gUnregisterSoundBank
 *   800243C4  gUpdateVoiceChannelMix
 *   80023314  gFlushSoundChannelsIfCvkActive
 * Every callee is a recording stand-in bound to its retail label with an asm
 * alias, and every D_ label is a harness-owned fixture that is set before the
 * check that reads it.
 */
#include "leaf_kit.h"

/* Layouts mirrored from the units under test; each unit keeps its own private
 * copy, so the harness needs its own for the fixtures. */
struct Mix { s32 unk00, unk04, unk08; };
struct Ch { s32 unk00, unk04, unk08, unk0C, unk10, unk14, unk18; }; /* 0x1C-byte channel record */
struct Cmd {
    u32 unk00, unk04;
    s16 unk08, unk0A;
    u8 unk0C[8];
    s16 unk14;
    u8 unk16[6];
    u32 unk1C, unk20;
    u8 unk24[0x16];
    u16 unk3A, unk3C;
};
struct SoundChannelSlot { u8 unk00[0x0C]; s32 channel; u8 unk10[0x0C]; }; /* 0x1C bytes */
struct SoundSystem {
    s32 bankCount;
    void **banks;
    s32 channelCount;
    struct SoundChannelSlot *channels;
};

/* Harness-owned D_ fixtures. */
static struct Ch channel_table[4];
struct Ch *gChannelTable __asm__("D_800A07B4");
struct SoundSystem gSoundSystem __asm__("D_800A07A8");

/* Recording stand-ins for the callees of the units under test. */
static s32 lvl_calls, lvl_a0, lvl_a1, lvl_a2, lvl_out0, lvl_out1;
void stub_gComputeStereoVoiceLevels(u8 *a0, s32 a1, s32 a2, s32 *a3, s32 *a4)
    __asm__("func_800223B0");
void stub_gComputeStereoVoiceLevels(u8 *a0, s32 a1, s32 a2, s32 *a3, s32 *a4)
{
    lvl_calls++;
    lvl_a0 = (s32)a0;
    lvl_a1 = a1;
    lvl_a2 = a2;
    *a3 = lvl_out0;
    *a4 = lvl_out1;
}

static s32 spu_calls, spu_ch;
static struct Cmd spu_cmd;
void stub_gSpuSetVoiceAttributesOne(s32 ch, void *attr) __asm__("func_80099C58");
void stub_gSpuSetVoiceAttributesOne(s32 ch, void *attr)
{
    spu_calls++;
    spu_ch = ch;
    memcpy(&spu_cmd, attr, sizeof(spu_cmd));
}

static s32 offmask_calls, offmask_arg;
void stub_gQueueSoundVoiceOffMask(u32 mask) __asm__("func_80021AB4");
void stub_gQueueSoundVoiceOffMask(u32 mask)
{
    offmask_calls++;
    offmask_arg = (s32)mask;
    fck_record("func_80021AB4", (s32)mask, 0, 0);
}

static s32 flush_calls;
void stub_gFlushSoundChannelUpdates(void) __asm__("func_80021E1C");
void stub_gFlushSoundChannelUpdates(void)
{
    flush_calls++;
    fck_record("func_80021E1C", 0, 0, 0);
}

/* Units under test. */
extern void gSetSoundChannelMix(s32 index, struct Mix *mix) __asm__("func_800222CC");
extern void gQueueSoundChannelShutdown(void) __asm__("func_80021F3C");

static void test_set_sound_channel_mix(void)
{
    struct Mix mix;

    /* @leaf 800222CC source gSetSoundChannelMix.c: cmd.unk00 = 1 << voice index, bit 0x10 plus the pitch word when mix word 0 is nonnegative, bits 3 plus both levels when either level is nonnegative, then one SPU submit with the record's voice index */
    LK_FUNC("func_800222CC");
    gChannelTable = channel_table;
    lk_fill(channel_table, 0, sizeof(channel_table));
    channel_table[2].unk00 = 0x11223344; /* sample pointer handed to the level helper */
    channel_table[2].unk0C = 3;          /* hardware voice index */

    mix.unk00 = 0x55;
    mix.unk04 = 0x111;
    mix.unk08 = 0x222;
    lvl_calls = 0;
    spu_calls = 0;
    lvl_out0 = 0x100;
    lvl_out1 = -5;
    gSetSoundChannelMix(2, &mix);
    FCK_EQ(lvl_calls, 1, "level helper called once");
    FCK_EQ(lvl_a0, 0x11223344, "sample pointer comes from the channel record");
    FCK_EQ(lvl_a1, 0x111, "mix word +4 is the base level argument");
    FCK_EQ(lvl_a2, 0x222, "mix word +8 is the pan argument");
    FCK_EQ(spu_calls, 1, "one SPU submit");
    FCK_EQ(spu_ch, 3, "SPU submit uses the record voice index");
    FCK_EQ(spu_cmd.unk00, 8, "cmd voice mask is 1 << 3");
    FCK_EQ(spu_cmd.unk04, 0x13, "pitch bit 0x10 plus volume bits 3");
    FCK_EQ(spu_cmd.unk14, 0x55, "nonnegative pitch word stored at +0x14");
    FCK_EQ(spu_cmd.unk08, 0x100, "first level stored at +0x08");
    FCK_EQ(spu_cmd.unk0A, -5, "second level stored at +0x0A");

    /* Negative pitch word and both levels negative: the whole mask stays 0. */
    mix.unk00 = -7;
    lvl_out0 = -1;
    lvl_out1 = -2;
    gSetSoundChannelMix(2, &mix);
    FCK_EQ(spu_calls, 2, "second SPU submit");
    FCK_EQ(spu_cmd.unk04, 0, "negative pitch and negative levels clear the mask");
    FCK_EQ(spu_cmd.unk00, 8, "voice mask still 1 << 3");

    /* A zero first level counts as nonnegative: both volume bits and both
     * levels are stored even though the second level is negative. */
    mix.unk00 = 0x20;
    lvl_out0 = 0;
    lvl_out1 = -9;
    gSetSoundChannelMix(2, &mix);
    FCK_EQ(spu_cmd.unk04, 0x13, "zero first level still sets volume bits");
    FCK_EQ(spu_cmd.unk08, 0, "zero first level stored");
    FCK_EQ(spu_cmd.unk0A, -9, "negative second level stored too");
    FCK_EQ(spu_cmd.unk14, 0x20, "pitch word stored again");
}

static void test_queue_sound_channel_shutdown(void)
{
    static struct SoundChannelSlot slots[3];

    /* @leaf 80021F3C source gQueueSoundChannelShutdown.c: OR of 1 << channel over channelCount 0x1C-byte records, then func_80021AB4(mask) before gFlushSoundChannelUpdates() */
    LK_FUNC("func_80021F3C");
    lk_fill(slots, 0, sizeof(slots));
    slots[0].channel = 0;
    slots[1].channel = 5;
    slots[2].channel = 23;
    gSoundSystem.channelCount = 3;
    gSoundSystem.channels = slots;
    offmask_calls = 0;
    flush_calls = 0;
    fck_log_reset();
    gQueueSoundChannelShutdown();
    FCK_EQ(offmask_calls, 1, "voice-off mask queued once");
    FCK_EQ(offmask_arg, 0x00800021, "mask ORs 1<<0, 1<<5 and 1<<23");
    FCK_EQ(flush_calls, 1, "flush called once");
    {
        const char *order[] = { "func_80021AB4", "func_80021E1C" };
        fck_expect_order(order, 2, "mask queued before flush");
    }

    /* channel 31 sets the top bit; the count limits the walk to two records. */
    slots[0].channel = 31;
    slots[1].channel = 0;
    slots[2].channel = 7;
    gSoundSystem.channelCount = 2;
    offmask_calls = 0;
    flush_calls = 0;
    fck_log_reset();
    gQueueSoundChannelShutdown();
    FCK_EQ(offmask_arg, (s32)0x80000001, "channel 31 sets the top bit, count limits the walk");
    FCK_EQ(flush_calls, 1, "flush still called");

    gSoundSystem.channelCount = 0;
    offmask_calls = 0;
    flush_calls = 0;
    fck_log_reset();
    gQueueSoundChannelShutdown();
    FCK_EQ(offmask_calls, 1, "mask still queued for an empty list");
    FCK_EQ(offmask_arg, 0, "empty channel list queues mask 0");
    FCK_EQ(flush_calls, 1, "flush still called for an empty list");
}

int main(void)
{
    test_set_sound_channel_mix();
    test_queue_sound_channel_shutdown();
    return lk_done("leaf_sound_r5");
}
