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
struct TaggedObject { u8 pad[0xD]; s8 tag; };

/* Harness-owned D_ fixtures. */
static struct Ch channel_table[4];
struct Ch *gChannelTable __asm__("D_800A07B4");
struct SoundSystem gSoundSystem __asm__("D_800A07A8");
u8 gCvkSystemActive __asm__("D_8009F26C");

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

static s32 release_calls, release_index;
void stub_gReleaseSoundBankSpuHandle(s32 index) __asm__("func_80021998");
void stub_gReleaseSoundBankSpuHandle(s32 index)
{
    release_calls++;
    release_index = index;
}

/* Units under test. */
extern void gSetSoundChannelMix(s32 index, struct Mix *mix) __asm__("func_800222CC");
extern void gQueueSoundChannelShutdown(void) __asm__("func_80021F3C");
extern void gUnregisterSoundBank(s32 index) __asm__("func_80021DAC");
extern void gUpdateVoiceChannelMix(struct TaggedObject *object, s32 third, s32 second)
    __asm__("func_800243C4");
extern void gFlushSoundChannelsIfCvkActive(void) __asm__("func_80023314");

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

    /* A zero pitch word is nonnegative: bit 0x10 is set and +0x14 stores 0. */
    mix.unk00 = 0;
    lvl_out0 = -1;
    lvl_out1 = -1;
    gSetSoundChannelMix(2, &mix);
    FCK_EQ(spu_cmd.unk04, 0x10, "zero pitch word still sets bit 0x10");
    FCK_EQ(spu_cmd.unk14, 0, "zero pitch word stored at +0x14");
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

static void test_unregister_sound_bank(void)
{
    static void *bank_slots[5];

    /* @leaf 80021DAC source gUnregisterSoundBank.c: early return when bankCount < index, index < 0 or banks == 0 (index == bankCount is NOT rejected), otherwise func_80021998(index) then banks[index] = 0 */
    LK_FUNC("func_80021DAC");
    lk_fill(bank_slots, 0, sizeof(bank_slots));
    bank_slots[0] = (void *)0x1000;
    bank_slots[1] = (void *)0x2000;
    bank_slots[2] = (void *)0x3000;
    bank_slots[3] = (void *)0x4000;
    bank_slots[4] = (void *)0x5000;
    gSoundSystem.bankCount = 4;
    gSoundSystem.banks = bank_slots;
    release_calls = 0;

    gUnregisterSoundBank(2);
    FCK_EQ(release_calls, 1, "release helper called once");
    FCK_EQ(release_index, 2, "release helper gets the index");
    FCK_CHECK(bank_slots[2] == 0, "cleared table cell");
    FCK_CHECK(bank_slots[0] == (void *)0x1000, "other cells untouched (0)");
    FCK_CHECK(bank_slots[3] == (void *)0x4000, "other cells untouched (3)");

    gUnregisterSoundBank(-1);
    FCK_EQ(release_calls, 1, "negative index rejected before the call");
    FCK_CHECK(bank_slots[0] == (void *)0x1000, "negative index clears nothing");

    gUnregisterSoundBank(5);
    FCK_EQ(release_calls, 1, "index above bankCount rejected");
    FCK_CHECK(bank_slots[4] == (void *)0x5000, "rejected index clears nothing");

    /* The guard is bankCount < index, so index == bankCount still proceeds. */
    gUnregisterSoundBank(4);
    FCK_EQ(release_calls, 2, "index == bankCount is not rejected");
    FCK_EQ(release_index, 4, "release helper gets index 4");
    FCK_CHECK(bank_slots[4] == 0, "cell at index == bankCount cleared");

    /* Index 0 with a valid table is accepted: the guard is index < 0, not index < 1. */
    gUnregisterSoundBank(0);
    FCK_EQ(release_calls, 3, "index 0 is accepted");
    FCK_EQ(release_index, 0, "release helper gets index 0");
    FCK_CHECK(bank_slots[0] == 0, "cell 0 cleared");

    gSoundSystem.banks = 0;
    gUnregisterSoundBank(0);
    FCK_EQ(release_calls, 3, "null bank table rejected even for index 0");
    gSoundSystem.banks = bank_slots;
}

static void test_update_voice_channel_mix(void)
{
    struct TaggedObject object;

    /* @leaf 800243C4 source gUpdateVoiceChannelMix.c: stack mix {-1, second, third} submitted with the signed +0x0D tag byte as channel index to gSetSoundChannelMix (linked unchanged) */
    LK_FUNC("func_800243C4");
    gChannelTable = channel_table;
    lk_fill(channel_table, 0, sizeof(channel_table));
    lk_fill(&object, 0, sizeof(object));
    channel_table[2].unk00 = 0x55667788;
    channel_table[2].unk0C = 3;
    channel_table[0].unk00 = 0x99aabbcc;
    channel_table[0].unk0C = 0;
    object.tag = 2;
    lvl_calls = 0;
    spu_calls = 0;
    lvl_out0 = 0x40;
    lvl_out1 = 0x80;

    /* third = 0x222 lands in mix element 2, second = 0x111 in element 1. */
    gUpdateVoiceChannelMix(&object, 0x222, 0x111);
    FCK_EQ(lvl_calls, 1, "real gSetSoundChannelMix reached the level helper");
    FCK_EQ(lvl_a1, 0x111, "second argument is mix word +4 (level)");
    FCK_EQ(lvl_a2, 0x222, "third argument is mix word +8 (pan)");
    FCK_EQ(spu_calls, 1, "one SPU submit through the real callee");
    FCK_EQ(spu_ch, 3, "tag byte selects channel record 2 and its voice 3");
    FCK_EQ(spu_cmd.unk00, 8, "voice mask is 1 << 3");
    FCK_EQ(spu_cmd.unk04, 3, "mix word 0 is -1, so no pitch bit, only volume bits");
    FCK_EQ(spu_cmd.unk08, 0x40, "level stored from the helper output");
    FCK_EQ(spu_cmd.unk0A, 0x80, "pan-side level stored from the helper output");

    object.tag = 0;
    gUpdateVoiceChannelMix(&object, -1, 0x7f);
    FCK_EQ(lvl_a0, 0x99aabbcc, "tag 0 selects channel record 0");
    FCK_EQ(lvl_a1, 0x7f, "second argument forwarded again");
    FCK_EQ(lvl_a2, -1, "third argument forwarded again");
    FCK_EQ(spu_ch, 0, "voice 0 of record 0 submitted");
    FCK_EQ(spu_cmd.unk00, 1, "voice mask is 1 << 0");
}

static void test_flush_sound_channels_if_cvk_active(void)
{
    /* @leaf 80023314 source gFlushSoundChannelsIfCvkActive.c: gFlushSoundChannelUpdates called only when the gCvkSystemActive byte at D_8009F26C is nonzero */
    LK_FUNC("func_80023314");
    gCvkSystemActive = 0;
    flush_calls = 0;
    gFlushSoundChannelsIfCvkActive();
    FCK_EQ(flush_calls, 0, "inactive CVK does not flush");

    gCvkSystemActive = 1;
    gFlushSoundChannelsIfCvkActive();
    FCK_EQ(flush_calls, 1, "active CVK flushes once");

    gCvkSystemActive = 0x80;
    gFlushSoundChannelsIfCvkActive();
    FCK_EQ(flush_calls, 2, "any nonzero byte flushes");
}

int main(void)
{
    test_set_sound_channel_mix();
    test_queue_sound_channel_shutdown();
    test_unregister_sound_bank();
    test_update_voice_channel_mix();
    test_flush_sound_channels_if_cvk_active();
    return lk_done("leaf_sound_r5");
}
