/* QEMU checks of unchanged game units using synthetic fixtures. Expectations
 * come from the cited C bodies; they pin source behavior, not retail parity.
 */
#include "leaf_kit.h"

/* Ordered recorder shared by every recording stand-in below: one entry per
 * callee entry with its kind and up to four argument words. */
#define MOVIE_LOG_MAX 16
enum {
    LOG_KEY_OFF = 1,    /* func_80098C68 gSpuSetVoiceKey        */
    LOG_NOISE_MASK,     /* func_80098788 gUpdateSpuVoiceNoiseMask */
    LOG_DIV64,          /* func_800966B0 gDivSigned64           */
    LOG_VLC_BUILD,      /* func_80089A88 gBuildMovieVlcTables   */
    LOG_DITHER,         /* func_80085F1C gMovieBuildDitherTables */
    LOG_ALLOC           /* func_80017EBC gAllocMemory           */
};

static s32 log_kind[MOVIE_LOG_MAX];
static s32 log_a0[MOVIE_LOG_MAX];
static s32 log_a1[MOVIE_LOG_MAX];
static s32 log_a2[MOVIE_LOG_MAX];
static s32 log_a3[MOVIE_LOG_MAX];
static s32 log_n;

static void log_reset(void)
{
    log_n = 0;
}

static void log_rec(s32 kind, s32 a0, s32 a1, s32 a2, s32 a3)
{
    if (log_n >= MOVIE_LOG_MAX) return; /* overflow is a harness bug */
    log_kind[log_n] = kind;
    log_a0[log_n] = a0;
    log_a1[log_n] = a1;
    log_a2[log_n] = a2;
    log_a3[log_n] = a3;
    log_n++;
}

/* Configured return values for the stand-ins; a test that depends on one
 * sets it before the call. */
static s32 div64_result;
static u32 noise_result;
static u32 alloc_result;

/* ------------------------------------------------------------------ */
/* Recording stand-ins, each bound to its retail label so a wrong        */
/* binding is a link error. They only record and return the configured   */
/* value; none of them replaces a unit under test.                       */

void gSpuSetVoiceKey(s32 mode, u32 mask) __asm__("func_80098C68");
void gSpuSetVoiceKey(s32 mode, u32 mask)
{
    log_rec(LOG_KEY_OFF, mode, (s32)mask, 0, 0);
}

u32 gUpdateSpuVoiceNoiseMask(s32 mode, u32 mask) __asm__("func_80098788");
u32 gUpdateSpuVoiceNoiseMask(s32 mode, u32 mask)
{
    log_rec(LOG_NOISE_MASK, mode, (s32)mask, 0, 0);
    return noise_result;
}

s32 gDivSigned64(u32 lo, u32 hi, s32 a, s32 b) __asm__("func_800966B0");
s32 gDivSigned64(u32 lo, u32 hi, s32 a, s32 b)
{
    log_rec(LOG_DIV64, (s32)lo, (s32)hi, a, b);
    return div64_result;
}

void gBuildMovieVlcTables(u32 a, u32 b, void *sym) __asm__("func_80089A88");
void gBuildMovieVlcTables(u32 a, u32 b, void *sym)
{
    log_rec(LOG_VLC_BUILD, (s32)a, (s32)b, (s32)sym, 0);
}

void gMovieBuildDitherTables(void) __asm__("func_80085F1C");
void gMovieBuildDitherTables(void)
{
    log_rec(LOG_DITHER, 0, 0, 0, 0);
}

u32 gAllocMemory(s32 size, s32 mode) __asm__("func_80017EBC");
u32 gAllocMemory(s32 size, s32 mode)
{
    log_rec(LOG_ALLOC, size, mode, 0, 0);
    return alloc_result;
}

/* ------------------------------------------------------------------ */
/* Harness-owned D_ fixtures. The layout matches Unk8009F4D8 in           */
/* gHaltMovieAudioStream.c plus the mode word at +0x7B74 that            */
/* gMovieFrameDeadline.c reads. Every slot is set before the check that  */
/* reads it.                                                             */

struct MovieAudioState {
    u8 pad0[0x8];
    volatile s32 unk8;      /* +0x08 */
    u8 padC[0x7B58];
    volatile u32 unk7B64;   /* +0x7B64 */
    volatile u32 unk7B68;   /* +0x7B68 */
    volatile s32 unk7B6C;   /* +0x7B6C */
    volatile s32 unk7B70;   /* +0x7B70 */
    s32 unk7B74;            /* +0x7B74 */
};

static struct MovieAudioState movie_audio_state;
struct MovieAudioState *gMovieAudioState __asm__("D_8009F4D8") = &movie_audio_state;

u32 gMovieVlcTableA __asm__("D_8009F51C");
u32 gMovieVlcTableB __asm__("D_8009F520");
u8 gDefaultSymbolTable[0x60] __asm__("D_8009C560");

s32 gPreallocatedMovieVlcTableA __asm__("D_8009F948");
s32 gPreallocatedMovieVlcTableB __asm__("D_8009F94C");

/* ------------------------------------------------------------------ */
/* Units under test, declared with the prototypes of their own files.    */

extern void gHaltMovieAudioStream(void) __asm__("func_800876EC");
extern s32 gMovieFrameDeadline(u32 arg0) __asm__("func_80086F58");
extern void gMovieBuildVlcTables(void *arg0) __asm__("func_80089A40");
extern void gMoviePrepareDecodeTables(void) __asm__("func_80086134");
extern u32 gAllocMovieBuffer(s32 arg0) __asm__("func_8008799C");

static void test_halt_movie_audio(void)
{
    /* @leaf 800876EC source gHaltMovieAudioStream.c: clears +0x08, keys off unk7B64|unk7B68 with mode 0, then passes modes unk7B6C/unk7B70 with masks unk7B64/unk7B68 to the noise-mask driver in that order */
    LK_FUNC("func_800876EC");
    lk_fill(&movie_audio_state, 0, sizeof(movie_audio_state));
    movie_audio_state.unk8 = -1;
    movie_audio_state.unk7B64 = 0x00F000F0;
    movie_audio_state.unk7B68 = 0x0F0F0F0F;
    movie_audio_state.unk7B6C = 0x11;
    movie_audio_state.unk7B70 = -0x22;
    noise_result = 0x5A;
    log_reset();

    gHaltMovieAudioStream();
    FCK_EQ(movie_audio_state.unk8, 0, "state word +0x08 cleared");
    FCK_EQ(log_n, 3, "key-off plus two noise-mask calls");
    FCK_EQ(log_kind[0], LOG_KEY_OFF, "first call keys voices off");
    FCK_EQ(log_a0[0], 0, "key-off mode is 0");
    FCK_EQ(log_a1[0], 0x0FFF0FFF, "key-off mask is unk7B64 | unk7B68");
    FCK_EQ(log_kind[1], LOG_NOISE_MASK, "second call drives the noise mask");
    FCK_EQ(log_a0[1], 0x11, "first noise mode from +0x7B6C");
    FCK_EQ(log_a1[1], 0x00F000F0, "first noise mask from +0x7B64");
    FCK_EQ(log_kind[2], LOG_NOISE_MASK, "third call drives the second noise mask");
    FCK_EQ(log_a0[2], -0x22, "second noise mode from +0x7B70");
    FCK_EQ(log_a1[2], 0x0F0F0F0F, "second noise mask from +0x7B68");

    /* A second halt re-reads the state: the OR and both modes are fresh. */
    movie_audio_state.unk8 = 77;
    movie_audio_state.unk7B64 = 0x3;
    movie_audio_state.unk7B68 = 0xC;
    movie_audio_state.unk7B6C = 5;
    movie_audio_state.unk7B70 = 6;
    log_reset();
    gHaltMovieAudioStream();
    FCK_EQ(movie_audio_state.unk8, 0, "second halt clears +0x08 again");
    FCK_EQ(log_a1[0], 0xF, "key-off mask re-ORed");
    FCK_EQ(log_a0[1], 5, "first mode re-read");
    FCK_EQ(log_a1[1], 0x3, "first mask re-read");
    FCK_EQ(log_a0[2], 6, "second mode re-read");
    FCK_EQ(log_a1[2], 0xC, "second mask re-read");
}

static void test_frame_deadline(void)
{
    /* @leaf 80086F58 source gMovieFrameDeadline.c: returns arg0 << 10 unless the mode word is 1; in mode 1 the multu product arg0 * 0x271000 is passed as (lo, hi) with divisor 0xBB5 and zero high word to func_800966B0, whose result is returned */
    LK_FUNC("func_80086F58");
    lk_fill(&movie_audio_state, 0, sizeof(movie_audio_state));
    movie_audio_state.unk7B74 = 0;
    div64_result = -999;
    log_reset();

    FCK_EQ(gMovieFrameDeadline(0), 0, "zero index shifts to zero");
    FCK_EQ(gMovieFrameDeadline(5), 5120, "mode 0 returns arg0 << 10");
    FCK_EQ(gMovieFrameDeadline(0x40000), 0x10000000, "large index shifts without a divisor call");
    FCK_EQ(log_n, 0, "shift path makes no calls");

    movie_audio_state.unk7B74 = 2;
    FCK_EQ(gMovieFrameDeadline(7), 7168, "any mode other than 1 shifts");
    FCK_EQ(log_n, 0, "mode 2 still makes no calls");

    movie_audio_state.unk7B74 = 1;
    div64_result = -777;
    log_reset();
    FCK_EQ(gMovieFrameDeadline(3), -777, "mode 1 returns the divisor result");
    FCK_EQ(log_n, 1, "mode 1 calls the 64-bit divisor once");
    FCK_EQ(log_kind[0], LOG_DIV64, "divisor stand-in called");
    /* 3 * 0x271000 = 0x753000, so hi = 0. */
    FCK_EQ(log_a0[0], 0x753000, "low word of arg0 * 0x271000");
    FCK_EQ(log_a1[0], 0, "high word of arg0 * 0x271000");
    FCK_EQ(log_a2[0], 0xBB5, "divisor 2997");
    FCK_EQ(log_a3[0], 0, "divisor high word is zero");

    /* 0x100000 * 0x271000 = 0x27100000000: hi = 0x271, lo = 0. */
    div64_result = 424242;
    log_reset();
    FCK_EQ(gMovieFrameDeadline(0x100000), 424242, "second mode-1 call returns its own divisor result");
    FCK_EQ(log_a0[0], 0, "low word of the large product");
    FCK_EQ(log_a1[0], 0x271, "high word of the large product");
    FCK_EQ(log_a2[0], 0xBB5, "divisor unchanged");
}

static void test_build_vlc_tables(void)
{
    /* @leaf 80089A40 source gMovieBuildVlcTables.c: forwards (gMovieVlcTableA, gMovieVlcTableB, arg0) to func_80089A88 and substitutes D_8009C560 when arg0 is null */
    LK_FUNC("func_80089A40");
    gMovieVlcTableA = 0x1111;
    gMovieVlcTableB = 0x2222;
    log_reset();

    gMovieBuildVlcTables((void *)0x3333);
    FCK_EQ(log_n, 1, "one builder call");
    FCK_EQ(log_kind[0], LOG_VLC_BUILD, "builder stand-in called");
    FCK_EQ(log_a0[0], 0x1111, "table block A forwarded");
    FCK_EQ(log_a1[0], 0x2222, "table block B forwarded");
    FCK_EQ(log_a2[0], 0x3333, "non-null symbol source forwarded");

    gMovieVlcTableA = 0x4444;
    gMovieVlcTableB = 0x5555;
    log_reset();
    gMovieBuildVlcTables(0);
    FCK_EQ(log_n, 1, "null argument still builds once");
    FCK_EQ(log_a0[0], 0x4444, "table block A re-read per call");
    FCK_EQ(log_a1[0], 0x5555, "table block B re-read per call");
    FCK_EQ(log_a2[0], (s32)gDefaultSymbolTable, "null arg0 selects D_8009C560");
}

static void test_prepare_decode_tables(void)
{
    /* @leaf 80086134 source gMoviePrepareDecodeTables.c: passes (D_8009F948, D_8009F94C, 0) to func_80089A88, then calls func_80085F1C */
    LK_FUNC("func_80086134");
    gPreallocatedMovieVlcTableA = 0xAAAA;
    gPreallocatedMovieVlcTableB = 0xBBBB;
    log_reset();

    gMoviePrepareDecodeTables();
    FCK_EQ(log_n, 2, "VLC build then dither build");
    FCK_EQ(log_kind[0], LOG_VLC_BUILD, "VLC tables built first");
    FCK_EQ(log_a0[0], 0xAAAA, "preallocated table A forwarded");
    FCK_EQ(log_a1[0], 0xBBBB, "preallocated table B forwarded");
    FCK_EQ(log_a2[0], 0, "third argument is zero");
    FCK_EQ(log_kind[1], LOG_DITHER, "dither tables built second");
}

static void test_alloc_movie_buffer(void)
{
    /* @leaf 8008799C source gAllocMovieBuffer.c: forwards (arg0, 2) to func_80017EBC and returns the allocator pointer left in $v0 */
    LK_FUNC("func_8008799C");
    alloc_result = 0x80123400;
    log_reset();

    FCK_EQ((s32)gAllocMovieBuffer(0x1800), (s32)0x80123400, "allocator pointer returned in $v0");
    FCK_EQ(log_n, 1, "one allocator call");
    FCK_EQ(log_kind[0], LOG_ALLOC, "allocator stand-in called");
    FCK_EQ(log_a0[0], 0x1800, "requested size forwarded");
    FCK_EQ(log_a1[0], 2, "mode 2 free-range search");

    alloc_result = 0;
    log_reset();
    FCK_EQ((s32)gAllocMovieBuffer(0x40), 0, "failed allocation returns null");
    FCK_EQ(log_a0[0], 0x40, "second size forwarded");
    FCK_EQ(log_a1[0], 2, "mode still 2");
}

int main(void)
{
    test_halt_movie_audio();
    test_frame_deadline();
    test_build_vlc_tables();
    test_prepare_decode_tables();
    test_alloc_movie_buffer();
    return lk_done("leaf_movie_r5");
}
