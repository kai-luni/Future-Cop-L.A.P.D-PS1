/* Scene/state leaves: unchanged original units on synthetic RAM and recording
 * stand-ins. This measures arguments, call order and RAM accesses, not the GPU,
 * allocator, memory card, voice playback, or light pool itself.
 */
#include "leaf_kit.h"

struct Unk6C488Stats {
    u8 unk00[0x8A];
    s16 unk8A;
};

struct Unk6C488 {
    u8 unk00[0xAC];
    struct Unk6C488Stats *stats;
};

struct Unk6CA68 {
    void *first;
    void *second;
};

extern void gRefreshLobeArcWeaponSound(struct Unk6C488 *object) __asm__("func_8006C488");
extern void gShutdownProfileSubsystem(void) __asm__("func_8007FA48");
extern void gWriteGpuControlCommandAndCache(u32 value) __asm__("func_80094928");
extern void gFreeModelPairBlock(struct Unk6CA68 *object) __asm__("func_8006CA68");

u8 *gSaveProfileImage __asm__("D_8009F92C");
u32 *gGpuGp1PortPtr __asm__("D_8009DEC8");

/* The unit has a HI16 relocation but a hard-coded low immediate. Keep the
 * fixture symbol at +0x62C8 in a 64 KiB-aligned block, with room for guards.
 */
extern u8 gpu_cache_region[0x6500];
__asm__(".bss\n.align 16\n.globl gpu_cache_region\ngpu_cache_region:\n"
        ".space 0x62c8\n.globl D_800A62C8\nD_800A62C8:\n.space 0x238\n.text\n");

static const char refresh_call[] = "func_80046CF0";
static const char free_call[] = "func_800181D4";
static const char clear_call[] = "func_80020600";

void record_refresh(struct Unk6C488 *object, s32 state) __asm__("func_80046CF0");
void record_refresh(struct Unk6C488 *object, s32 state)
{
    fck_record(refresh_call, (s32)object, state, 0);
}

void record_free(void *block) __asm__("func_800181D4");
void record_free(void *block)
{
    fck_record(free_call, (s32)block, 0, 0);
}

/* func_80020600 is not linked into this suite, so the shutdown unit's call
 * resolves to this recording stand-in.
 */
void record_clear(void) __asm__("func_80020600");
void record_clear(void)
{
    fck_record(clear_call, 0, 0, 0);
}

static void test_refresh(void)
{
    static const struct {
        s16 word;
        s32 state;
    } cases[] = { { -32768, 0x32 }, { -1, 0x32 }, { 0, 0x32 },
                  { 1, 0x33 }, { 32767, 0x33 } };
    struct Unk6C488Stats stats;
    struct Unk6C488 object;
    unsigned int i;
    const char *order[] = { refresh_call };

    /* @leaf 8006C488 source signed stats halfword selects state and forwards entity */
    LK_FUNC("func_8006C488");
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        lk_fill(&stats, 0xA6, sizeof(stats));
        lk_fill(&object, 0x35, sizeof(object));
        stats.unk8A = cases[i].word;
        object.stats = &stats;
        fck_log_reset();
        gRefreshLobeArcWeaponSound(&object);
        fck_expect_order(order, 1, "weapon sound refresh");
        FCK_EQ(fck_log[0].a0, &object, "refresh forwards object");
        FCK_EQ(fck_log[0].a1, cases[i].state, "refresh selects state");
        FCK_EQ(stats.unk8A, cases[i].word, "refresh leaves stats unchanged");
    }
}

static void test_shutdown(void)
{
    struct {
        u8 padding[0x904];
        void *manager;
    } image;
    u32 manager;
    const char *order[] = { clear_call, free_call, free_call };

    /* @leaf 8007FA48 source clear then free embedded manager pointer then profile image */
    LK_FUNC("func_8007FA48");
    lk_fill(&image, 0xA7, sizeof(image));
    image.manager = &manager;
    gSaveProfileImage = (u8 *)&image;
    fck_log_reset();
    gShutdownProfileSubsystem();
    fck_expect_order(order, 3, "profile shutdown");
    FCK_EQ(fck_log[1].a0, &manager, "first free uses the pointer at image + 0x904");
    FCK_EQ(fck_log[2].a0, &image, "second free uses the image pointer");
    FCK_EQ(gSaveProfileImage, &image, "shutdown does not clear image pointer");
}

static void test_gpu_write(void)
{
    static const struct {
        u32 word;
        int offset;
        u8 byte;
    } cases[] = {
        { 0x00123480U, 0x62C8, 0x80 },
        { 0x13FEDC27U, 0x62DB, 0x27 },
        { 0xFFABCD00U, 0x63C7, 0x00 }
    };
    u32 port[3];
    unsigned int i;
    u32 *aliased_port;

    /* @leaf 80094928 source GP1 word store precedes high-byte-indexed low-byte cache store */
    LK_FUNC("func_80094928");
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        lk_fill(gpu_cache_region, 0x5A, sizeof(gpu_cache_region));
        port[0] = 0x11223344U;
        port[1] = 0x12345678U;
        port[2] = 0x66778899U;
        gGpuGp1PortPtr = &port[1];
        gWriteGpuControlCommandAndCache(cases[i].word);
        FCK_EQ(port[0], 0x11223344U, "GP1 preceding word untouched");
        FCK_EQ(port[1], cases[i].word, "GP1 receives the full word");
        FCK_EQ(port[2], 0x66778899U, "GP1 following word untouched");
        FCK_EQ(gpu_cache_region[cases[i].offset], cases[i].byte, "cache receives low byte at high-byte index");
        FCK_CHECK(lk_all(gpu_cache_region, 0, cases[i].offset, 0x5A), "preceding cache bytes untouched");
        FCK_CHECK(lk_all(gpu_cache_region, cases[i].offset + 1, sizeof(gpu_cache_region), 0x5A),
                  "following cache bytes untouched");
    }

    /* Alias the RAM port with the cache to distinguish the two write orders.
     * Cache index 6 replaces byte 2 of the little-endian port word at index 4.
     */
    lk_fill(gpu_cache_region, 0x5A, sizeof(gpu_cache_region));
    aliased_port = (u32 *)(gpu_cache_region + 0x62CC);
    gGpuGp1PortPtr = aliased_port;
    gWriteGpuControlCommandAndCache(0x06ABCD81U);
    FCK_EQ(*aliased_port, 0x0681CD81U, "cache byte lands after full GP1 word");
}

static void test_free_pair(void)
{
    struct Unk6CA68 pair;
    u32 first, second;
    const char *order[] = { free_call, free_call, free_call };

    /* @leaf 8006CA68 source forwards both members in order before freeing pair, even for nulls */
    LK_FUNC("func_8006CA68");
    pair.first = &first;
    pair.second = &second;
    fck_log_reset();
    gFreeModelPairBlock(&pair);
    fck_expect_order(order, 3, "free pair");
    FCK_EQ(fck_log[0].a0, &first, "first free uses first member");
    FCK_EQ(fck_log[1].a0, &second, "second free uses second member");
    FCK_EQ(fck_log[2].a0, &pair, "last free uses pair");

    pair.first = 0;
    pair.second = 0;
    fck_log_reset();
    gFreeModelPairBlock(&pair);
    fck_expect_order(order, 3, "free pair with null members");
    FCK_EQ(fck_log[0].a0, 0, "null first member forwarded");
    FCK_EQ(fck_log[1].a0, 0, "null second member forwarded");
    FCK_EQ(fck_log[2].a0, &pair, "last free still uses pair");
}

int main(void)
{
    test_refresh();
    test_shutdown();
    test_gpu_write();
    test_free_pair();
    return lk_done("leaf_scene_r6");
}
