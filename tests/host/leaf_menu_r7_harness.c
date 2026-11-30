/* Round 7 boot-frontend pause/menu and frame band: six unchanged original
 * units under qemu-mipsel. The pause-menu units link the real
 * gOpenPauseOrConfirmMenu (8007F5D0), so the pause-flag store is observed at
 * menu-activation time, not just after the outer call. Every other callee is
 * a recording stand-in bound to its retail label; the SE trigger comes from
 * the shared sound mock.
 *
 * Expectations are derived from the named units' source bodies and their
 * in-repo callers, not captured output.
 */
/* @mock sound_mock */
#include "leaf_kit.h"
#include "sound_mock.h"

/* D_ fixtures: the harness defines every global the units touch and sets it
 * before each check (no reliance on zero or retail init). */
u8 gPauseFlag __asm__("D_8009F3E8");
u8 gArmedFlag __asm__("D_8009FAC4");
u8 gRowClearFlag __asm__("D_8009FA10");
u8 gScreenDescriptor[16] __asm__("D_800A3838");
u8 gMenuDescriptor[16] __asm__("D_800A3808");
s32 gSubScreenActive __asm__("D_8009F5C0");

extern void gLeavePauseMenu(void) __asm__("func_8007F618");
extern void gRequestPauseMenu(s32 a0) __asm__("func_8007F648");
extern void gOpenPauseOrConfirmMenu(void) __asm__("func_8007F5D0");
extern void gTickLoadingScreenAssets(void) __asm__("func_80025348");
extern void gPresentInteractiveScreenFrame(void) __asm__("func_80027EBC");
extern void gEndSubScreenFrame(void) __asm__("func_8001BBAC");

/* One shared step clock across the sound mock (via its observer hook) and the
 * recording stand-ins, so call order is asserted, not assumed. Each recorder
 * also snapshots gPauseFlag, proving a store already happened at handoff. */
static int step;
static int sfx_step;
static s32 pause_flag_at_sfx;
static struct {
    int count, step;
    u8 *panel;
    s32 mode;
    s32 pause_flag_at_call;
} menu_call;
static struct {
    int count, step;
    s32 mode;
    s32 parity_at_call;
} submit_call;
static struct {
    int count, step;
} load_call;

static void on_sound(s32 kind, s32 arg0, s32 arg1)
{
    if (kind == FCM_SOUND_CALL_SFX) {
        sfx_step = ++step;
        pause_flag_at_sfx = gPauseFlag;
    }
}

void record_menu_panel(u8 *panel, s32 mode) __asm__("func_80078650");
void record_menu_panel(u8 *panel, s32 mode)
{
    menu_call.count++;
    menu_call.step = ++step;
    menu_call.panel = panel;
    menu_call.mode = mode;
    menu_call.pause_flag_at_call = gPauseFlag;
}

void record_submit_frame(s32 mode) __asm__("func_8001B4A8");
void record_submit_frame(s32 mode)
{
    submit_call.count++;
    submit_call.step = ++step;
    submit_call.mode = mode;
    submit_call.parity_at_call = gSubScreenActive;
}

void record_load_assets(void) __asm__("func_80024EC8");
void record_load_assets(void)
{
    load_call.count++;
    load_call.step = ++step;
}

static void reset_recorders(void)
{
    fcm_sound_reset();
    step = 0;
    sfx_step = 0;
    pause_flag_at_sfx = -1;
    memset(&menu_call, 0, sizeof(menu_call));
    memset(&submit_call, 0, sizeof(submit_call));
    memset(&load_call, 0, sizeof(load_call));
}

/* @leaf 8007F618 source plays cue 0x49, clears D_8009F3E8 before restoring the screen via the real 8007F5D0, on both descriptor branches */
static void test_8007F618(void)
{
    LK_FUNC("func_8007F618");

    /* Unarmed with a cleared row: the restore picks the screen descriptor. */
    lk_fill(gScreenDescriptor, 0x11, sizeof(gScreenDescriptor));
    lk_fill(gMenuDescriptor, 0x22, sizeof(gMenuDescriptor));
    gPauseFlag = 1;
    gArmedFlag = 0;
    gRowClearFlag = 7;
    reset_recorders();
    gLeavePauseMenu();
    FCK_EQ(fcm_sound.sfx_calls, 1, "exactly one nonpositional sound cue");
    FCK_EQ(fcm_sound.sfx_last_id, 0x49, "cue id 0x49");
    FCK_EQ(fcm_sound.sfx_last_arg1, 0, "cue second argument 0");
    FCK_EQ(pause_flag_at_sfx, 1, "pause flag still set while the cue plays");
    FCK_CHECK(sfx_step > 0 && menu_call.step > 0 && sfx_step < menu_call.step,
              "sound cue before the menu restore");
    FCK_EQ(menu_call.count, 1, "menu restore invoked once");
    FCK_EQ((s32)menu_call.panel, (s32)gScreenDescriptor, "screen descriptor selected");
    FCK_EQ(menu_call.mode, 1, "panel activated with mode 1");
    FCK_EQ(menu_call.pause_flag_at_call, 0, "pause flag cleared before the restore");
    FCK_EQ(gPauseFlag, 0, "pause flag cleared after the call");
    FCK_CHECK(lk_all(gScreenDescriptor, 0, sizeof(gScreenDescriptor), 0x11),
              "screen descriptor bytes untouched");
    FCK_CHECK(lk_all(gMenuDescriptor, 0, sizeof(gMenuDescriptor), 0x22),
              "menu descriptor bytes untouched");

    /* Armed: the restore picks the menu descriptor instead. */
    gPauseFlag = 1;
    gArmedFlag = 3;
    gRowClearFlag = 9;
    reset_recorders();
    gLeavePauseMenu();
    FCK_EQ(fcm_sound.sfx_calls, 1, "second run plays one cue");
    FCK_EQ(fcm_sound.sfx_last_id, 0x49, "second run cue id 0x49");
    FCK_EQ(menu_call.count, 1, "second run restores once");
    FCK_EQ((s32)menu_call.panel, (s32)gMenuDescriptor, "armed selects the menu descriptor");
    FCK_EQ(menu_call.mode, 1, "second run panel mode 1");
    FCK_EQ(gPauseFlag, 0, "second run clears the pause flag");
}

/* @leaf 8007F648 source input 3 sets D_8009F3E8 before the menu call; every other input leaves the flag and the menu untouched */
static void test_8007F648(void)
{
    static const s32 others[] = {0, 1, 2, 4, -1};
    unsigned i;

    LK_FUNC("func_8007F648");
    gArmedFlag = 0;
    gRowClearFlag = 1;

    gPauseFlag = 0;
    reset_recorders();
    gRequestPauseMenu(3);
    FCK_EQ(gPauseFlag, 1, "input 3 sets the pause flag");
    FCK_EQ(menu_call.count, 1, "input 3 invokes the menu once");
    FCK_EQ(menu_call.pause_flag_at_call, 1, "flag stored before the menu call");
    FCK_EQ((s32)menu_call.panel, (s32)gScreenDescriptor, "unarmed, row clear: screen descriptor");
    FCK_EQ(menu_call.mode, 1, "panel mode 1");

    for (i = 0; i < sizeof(others) / sizeof(others[0]); i++) {
        gPauseFlag = 0;
        reset_recorders();
        gRequestPauseMenu(others[i]);
        FCK_EQ(menu_call.count, 0, "non-3 input does not invoke the menu");
        FCK_EQ(gPauseFlag, 0, "non-3 input leaves a clear flag clear");
        FCK_EQ(fcm_sound.sfx_calls, 0, "non-3 input plays no sound");
    }
    gPauseFlag = 1;
    reset_recorders();
    gRequestPauseMenu(2);
    FCK_EQ(gPauseFlag, 1, "non-3 input leaves a set flag set");
    FCK_EQ(menu_call.count, 0, "non-3 input skips the menu even when set");
}

/* @leaf 8007F5D0 source selects D_800A3838 only when D_8009FAC4==0 and D_8009FA10!=0, else D_800A3808; both paths pass mode 1 */
static void test_8007F5D0(void)
{
    LK_FUNC("func_8007F5D0");

    lk_fill(gScreenDescriptor, 0x33, sizeof(gScreenDescriptor));
    lk_fill(gMenuDescriptor, 0x44, sizeof(gMenuDescriptor));

    /* Taken branch: armed clear, row clear set. */
    gArmedFlag = 0;
    gRowClearFlag = 5;
    reset_recorders();
    gOpenPauseOrConfirmMenu();
    FCK_EQ(menu_call.count, 1, "one panel activation");
    FCK_EQ((s32)menu_call.panel, (s32)gScreenDescriptor, "screen descriptor when unarmed and row clear");
    FCK_EQ(menu_call.mode, 1, "mode 1 on the taken branch");

    /* Else branch, row clear zero. */
    gArmedFlag = 0;
    gRowClearFlag = 0;
    reset_recorders();
    gOpenPauseOrConfirmMenu();
    FCK_EQ(menu_call.count, 1, "one panel activation on row-clear-zero");
    FCK_EQ((s32)menu_call.panel, (s32)gMenuDescriptor, "menu descriptor when row clear is zero");
    FCK_EQ(menu_call.mode, 1, "mode 1 on the row-clear-zero branch");

    /* Else branch, armed set. */
    gArmedFlag = 2;
    gRowClearFlag = 5;
    reset_recorders();
    gOpenPauseOrConfirmMenu();
    FCK_EQ(menu_call.count, 1, "one panel activation when armed");
    FCK_EQ((s32)menu_call.panel, (s32)gMenuDescriptor, "menu descriptor when armed");
    FCK_EQ(menu_call.mode, 1, "mode 1 on the armed branch");
    FCK_EQ(gArmedFlag, 2, "armed flag only read, not written");
    FCK_EQ(gRowClearFlag, 5, "row-clear flag only read, not written");
    FCK_CHECK(lk_all(gScreenDescriptor, 0, sizeof(gScreenDescriptor), 0x33),
              "screen descriptor bytes untouched");
    FCK_CHECK(lk_all(gMenuDescriptor, 0, sizeof(gMenuDescriptor), 0x44),
              "menu descriptor bytes untouched");
}

/* @leaf 80025348 source calls func_8001B4A8(1) first, then gLoadQueuedAssets; no other callee runs */
static void test_80025348(void)
{
    LK_FUNC("func_80025348");
    reset_recorders();
    gTickLoadingScreenAssets();
    FCK_EQ(submit_call.count, 1, "frame submit called once");
    FCK_EQ(submit_call.mode, 0x1, "submit mode 1");
    FCK_EQ(load_call.count, 1, "asset pass called once");
    FCK_CHECK(submit_call.step > 0 && load_call.step > 0 &&
              submit_call.step < load_call.step,
              "submit(1) runs before the asset pass");
    FCK_EQ(menu_call.count, 0, "no menu panel touched");
    FCK_EQ(fcm_sound.sfx_calls, 0, "no sound played");

    reset_recorders();
    gTickLoadingScreenAssets();
    FCK_EQ(submit_call.count, 1, "second tick submits once");
    FCK_EQ(load_call.count, 1, "second tick loads once");
}

/* @leaf 80027EBC source dispatches assets first, then presents with func_8001B4A8(1) - the reverse order of 80025348, matching its caller func_80027EE4 */
static void test_80027EBC(void)
{
    LK_FUNC("func_80027EBC");
    reset_recorders();
    gPresentInteractiveScreenFrame();
    FCK_EQ(load_call.count, 1, "asset dispatch called once");
    FCK_EQ(submit_call.count, 1, "frame present called once");
    FCK_EQ(submit_call.mode, 0x1, "present mode 1");
    FCK_CHECK(load_call.step > 0 && submit_call.step > 0 &&
              load_call.step < submit_call.step,
              "assets dispatched before the present");
    FCK_EQ(menu_call.count, 0, "no menu panel touched");
    FCK_EQ(fcm_sound.sfx_calls, 0, "no sound played");
}

/* @leaf 8001BBAC source calls func_8001B4A8(0), then increments D_8009F5C0 and wraps 2 -> 0, so the parity alternates 0/1 */
static void test_8001BBAC(void)
{
    static const struct {
        s32 start, expect;
    } cases[] = {
        {0, 1},
        {1, 0},   /* ++ hits 2, then wraps to 0 */
        {5, 0}    /* any value >= 1 wraps */
    };
    unsigned i;

    LK_FUNC("func_8001BBAC");
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        gSubScreenActive = cases[i].start;
        reset_recorders();
        gEndSubScreenFrame();
        FCK_EQ(submit_call.count, 1, "frame end called once");
        FCK_EQ(submit_call.mode, 0, "end mode 0");
        FCK_EQ(submit_call.parity_at_call, cases[i].start, "callee sees the pre-increment parity");
        FCK_EQ(gSubScreenActive, cases[i].expect, "parity counter after the call");
    }
    FCK_EQ(load_call.count, 0, "no asset pass in the sub-screen path");
    FCK_EQ(menu_call.count, 0, "no menu panel in the sub-screen path");
}

int main(void)
{
    fcm_sound_observer = on_sound;
    test_8007F618();
    test_8007F648();
    test_8007F5D0();
    test_80025348();
    test_80027EBC();
    test_8001BBAC();
    return lk_done("leaf_menu_r7");
}
