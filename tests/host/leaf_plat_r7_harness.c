/* Platform register/DMA/driver band (round 7): six unchanged
 * src/game/platform units under qemu-mipsel, each with at least three checks.
 *
 *  - gArmGpuDmaTimeout (800951D8): tick + 0xF0 into D_8009DEFC, D_8009DF00
 *    cleared. The tick source func_80091270 is a recording stand-in.
 *  - gQueueDirectGpuDmaJob (80094A18): forwards (arg0, arg1, 0, arg2) to
 *    func_80094A3C; the stand-in records all four words.
 *  - gInstallGpuQueueDmaCallback (80095808): installs the address of
 *    func_80094CEC on DMA channel 2 through func_800914E0; both are stand-ins,
 *    the callback symbol itself exists so the unit's lui/addiu resolves.
 *  - gInitCdDriverChain (8008D784): func_8008DC40 then func_8008DE20, order
 *    asserted through one shared sequence counter.
 *  - gReleaseCardEventServices (8002078C): func_8002036C then func_8002059C.
 *  - gEnableCpuInterrupts (8008C9E0): ORs 0x401 into the COP0 status register.
 *
 * Every callee above is a plain jal with a known retail label, so each stand-in
 * is bound directly to that label with __asm__("func_XXXXXXXX"); the linker
 * would fail rather than silently call a different function.
 *
 * COP0 substitution (the only one): qemu-mipsel user mode raises SIGILL on
 * mfc0/mtc0 (probe: "uncaught target signal 4"), so gEnableCpuInterrupts cannot
 * touch a real COP0. A SIGILL handler - same pattern as the SIGSEGV kseg0 trap
 * in leaf_cd_r3_harness.c - decodes the faulting COP0 instruction, services
 * register $12 from a harness-owned cell and skips the instruction. Both the
 * harness's own mtc0/mfc0 helpers and the unit's inline mfc0/ori/mtc0 sequence
 * go through that handler, so the unit itself runs unchanged and the
 * observable state is the emulated status word. The mask arithmetic is
 * documented at the test: 0x401 = bit 0 (IE) | bit 10 (IM2), and OR is
 * idempotent, so the result is always old | 0x401.
 *
 * Expected values are literals derived from the unit bodies, never captured
 * from running them.
 */
#include "leaf_kit.h"

/* ------------------------------------------------------------------ *
 * Harness-owned globals the units reference (D_ labels).             *
 * ------------------------------------------------------------------ */
s32 gTimeoutStamp __asm__("D_8009DEFC");
s32 gPendingDeadline __asm__("D_8009DF00");

/* ------------------------------------------------------------------ *
 * Units under test (prototypes copied from the units' declarations).  *
 * ------------------------------------------------------------------ */
extern void gArmGpuDmaTimeout(void) __asm__("func_800951D8");
extern void gQueueDirectGpuDmaJob(s32 arg0, s32 arg1, s32 arg2)
    __asm__("func_80094A18");
extern void gInstallGpuQueueDmaCallback(void) __asm__("func_80095808");
extern void gInitCdDriverChain(void) __asm__("func_8008D784");
extern void gReleaseCardEventServices(void) __asm__("func_8002078C");
extern void gEnableCpuInterrupts(void) __asm__("func_8008C9E0");

/* ------------------------------------------------------------------ *
 * Shared call recorder: one entry per stand-in call with a global    *
 * sequence number, so call order across different stand-ins is       *
 * assertable.                                                        *
 * ------------------------------------------------------------------ */
#define REC_MAX 16

struct PlatRec {
    int seq;
    const char *name;
    s32 a[4];
};

static struct PlatRec rec[REC_MAX];
static int rec_count, rec_seq;

static void rec_reset(void)
{
    int i;
    rec_count = 0;
    rec_seq = 0;
    for (i = 0; i < REC_MAX; i++) {
        rec[i].seq = 0;
        rec[i].name = 0;
        rec[i].a[0] = rec[i].a[1] = rec[i].a[2] = rec[i].a[3] = 0;
    }
}

static void rec_add(const char *name, s32 a0, s32 a1, s32 a2, s32 a3)
{
    if (rec_count < REC_MAX) {
        rec[rec_count].seq = ++rec_seq;
        rec[rec_count].name = name;
        rec[rec_count].a[0] = a0;
        rec[rec_count].a[1] = a1;
        rec[rec_count].a[2] = a2;
        rec[rec_count].a[3] = a3;
        rec_count++;
    }
}

static int rec_is(int i, const char *name)
{
    const char *a, *b;
    if (i < 0 || i >= rec_count) return 0;
    a = rec[i].name;
    b = name;
    if (!a) return 0;
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

/* ------------------------------------------------------------------ *
 * Recording stand-ins bound to the retail callee labels.             *
 * ------------------------------------------------------------------ */
static s32 vsync_ret;

s32 gVSyncWait(s32 input) __asm__("func_80091270");
s32 gVSyncWait(s32 input)
{
    rec_add("func_80091270", input, 0, 0, 0);
    return vsync_ret;
}

void gSubmitGpuDmaJob(s32 arg0, s32 arg1, s32 arg2, s32 arg3)
    __asm__("func_80094A3C");
void gSubmitGpuDmaJob(s32 arg0, s32 arg1, s32 arg2, s32 arg3)
{
    rec_add("func_80094A3C", arg0, arg1, arg2, arg3);
}

void gSetDmaCallback(int channel, void (*callback)(void))
    __asm__("func_800914E0");
void gSetDmaCallback(int channel, void (*callback)(void))
{
    rec_add("func_800914E0", channel, (s32)(unsigned long)callback, 0, 0);
}

/* The unit only takes this symbol's address; it is never called here. */
void gWaitImageTransferFrame(void) __asm__("func_80094CEC");
void gWaitImageTransferFrame(void)
{
    rec_add("func_80094CEC", 0, 0, 0, 0);
}

void gBiosStopCard(void) __asm__("func_8008DC40");
void gBiosStopCard(void)
{
    rec_add("func_8008DC40", 0, 0, 0, 0);
}

void gPatchCdKernelBlock(void) __asm__("func_8008DE20");
void gPatchCdKernelBlock(void)
{
    rec_add("func_8008DE20", 0, 0, 0, 0);
}

void gReleaseMcEvents(void) __asm__("func_8002036C");
void gReleaseMcEvents(void)
{
    rec_add("func_8002036C", 0, 0, 0, 0);
}

void gReleaseMcCallback(void) __asm__("func_8002059C");
void gReleaseMcCallback(void)
{
    rec_add("func_8002059C", 0, 0, 0, 0);
}

/* ------------------------------------------------------------------ *
 * COP0 status ($12) trap: qemu-mipsel user mode raises SIGILL on      *
 * mfc0/mtc0, so the handler emulates the register and skips the       *
 * instruction. mips o32 sigcontext layout (verified against a         *
 * deliberate fault): sc[2] = pc, sc[4 + 2*r] = low word of $r.        *
 * ------------------------------------------------------------------ */
static volatile u32 cop0_status;
static volatile s32 trap_count, trap_bad, trap_installed;

struct PlatSigaction { u32 flags; u32 handler; u32 restorer; u32 mask[4]; };

void plat_sig_return(void) __asm__("plat_sig_return");
__asm__(".text\n.set noreorder\n.globl plat_sig_return\n"
        "plat_sig_return:\n\tli\t$2,4193\n\tsyscall\n\tnop\n.set reorder\n");

static void plat_sigill_handler(int sig, void *info, void *frame)
{
    u32 *sc = (u32 *)frame;
    u32 pc, insn, op, rs, rt, rd;
    (void)sig; (void)info;

    trap_count++;
    if (!sc) return;
    pc = sc[2];
    if (pc & 3) return;
    insn = *(volatile u32 *)pc;
    op = insn >> 26;
    if (op != 0x10) {
        /* qemu reports the branch PC when a delay slot faults. */
        u32 next = *(volatile u32 *)(pc + 4);
        if ((next >> 26) == 0x10) {
            pc = pc + 4;
            insn = next;
            op = 0x10;
        }
    }
    rs = (insn >> 21) & 31;
    rt = (insn >> 16) & 31;
    rd = (insn >> 11) & 31;
    if (op == 0x10 && rd == 12 && rs == 0) {          /* mfc0 rt, $12 */
        sc[4 + 2 * rt] = cop0_status;
    } else if (op == 0x10 && rd == 12 && rs == 4) {   /* mtc0 rt, $12 */
        cop0_status = sc[4 + 2 * rt];
    } else {
        trap_bad++;
    }
    {
        u32 prev = *(volatile u32 *)(pc - 4);
        if ((prev >> 26) == 0 && (prev & 0x3F) == 0x08) {   /* jr rs */
            sc[2] = sc[4 + 2 * ((prev >> 21) & 31)];
        } else {
            sc[2] = pc + 4;
        }
    }
}

static long plat_sigaction(int sig, struct PlatSigaction *act)
{
    register long v0 __asm__("$2") = 4194;        /* rt_sigaction */
    register long a0 __asm__("$4") = sig;
    register long a1 __asm__("$5") = (long)act;
    register long a2 __asm__("$6") = 0;
    register long a3 __asm__("$7") = 16;
    __asm__ volatile("syscall" : "+r"(v0) : "r"(a0), "r"(a1), "r"(a2), "r"(a3)
                     : "memory", "$8", "$9", "$10", "$11", "$12", "$13",
                       "$14", "$15", "$24", "$25");
    return v0;
}

static void plat_trap_install(void)
{
    struct PlatSigaction sa;
    sa.flags = 0x04000000u;                       /* SA_RESTORER (mips) */
    sa.handler = (u32)(unsigned long)&plat_sigill_handler;
    sa.restorer = (u32)(unsigned long)&plat_sig_return;
    sa.mask[0] = sa.mask[1] = sa.mask[2] = sa.mask[3] = 0;
    trap_installed = (plat_sigaction(4, &sa) == 0);   /* SIGILL */
}

static u32 plat_rd_status(void)
{
    u32 v;
    __asm__ volatile("mfc0 %0, $12\n\tnop" : "=r"(v));
    return v;
}

static void plat_wr_status(u32 v)
{
    __asm__ volatile("mtc0 %0, $12\n\tnop" : : "r"(v));
}

/* ------------------------------------------------------------------ *
 * Tests                                                               *
 * ------------------------------------------------------------------ */

/* @leaf 800951D8 source tick func_80091270(-1) plus 0xF0 lands in D_8009DEFC and D_8009DF00 is cleared */
static void test_800951D8(void)
{
    LK_FUNC("func_800951D8");

    gTimeoutStamp = 0x11111111;
    gPendingDeadline = 0x22222222;
    vsync_ret = 100;
    rec_reset();
    gArmGpuDmaTimeout();
    FCK_EQ(rec_count, 1, "exactly one callee call");
    FCK_CHECK(rec_is(0, "func_80091270"), "callee is the tick counter");
    FCK_EQ(rec[0].a[0], -1, "tick counter queried with -1");
    FCK_EQ(gTimeoutStamp, 100 + 0xF0, "deadline is tick + 0xF0");
    FCK_EQ(gPendingDeadline, 0, "pending marker cleared");

    gTimeoutStamp = 0x11111111;
    gPendingDeadline = 0x7ABCDEF0;
    vsync_ret = -500;
    rec_reset();
    gArmGpuDmaTimeout();
    FCK_EQ(rec_count, 1, "second call also queries once");
    FCK_EQ(rec[0].a[0], -1, "argument still -1");
    FCK_EQ(gTimeoutStamp, -500 + 0xF0, "signed tick plus 0xF0");
    FCK_EQ(gPendingDeadline, 0, "pending marker cleared from nonzero");

    /* Two's-complement wrap: 0x7FFFFFFF + 0xF0 = 0x800000EF. */
    vsync_ret = 0x7FFFFFFF;
    rec_reset();
    gArmGpuDmaTimeout();
    FCK_EQ(gTimeoutStamp, (s32)0x800000EF, "deadline wraps like the retail add");
    FCK_EQ(rec_count, 1, "still exactly one tick query");
}

/* @leaf 80094A18 source forwards (arg0, arg1, 0, arg2) to func_80094A3C */
static void test_80094A18(void)
{
    LK_FUNC("func_80094A18");

    rec_reset();
    gQueueDirectGpuDmaJob(0x11111111, 0x22222222, 0x33333333);
    FCK_EQ(rec_count, 1, "exactly one callee call");
    FCK_CHECK(rec_is(0, "func_80094A3C"), "callee is the queue submitter");
    FCK_EQ(rec[0].a[0], 0x11111111, "arg0 forwarded as job callback");
    FCK_EQ(rec[0].a[1], 0x22222222, "arg1 forwarded as direct pointer");
    FCK_EQ(rec[0].a[2], 0, "copy size is zero");
    FCK_EQ(rec[0].a[3], 0x33333333, "arg2 forwarded as fourth argument");

    rec_reset();
    gQueueDirectGpuDmaJob(-1, 0x7F123456, -77);
    FCK_EQ(rec_count, 1, "second call also submits once");
    FCK_EQ(rec[0].a[0], -1, "signed arg0 preserved");
    FCK_EQ(rec[0].a[1], 0x7F123456, "arg1 preserved");
    FCK_EQ(rec[0].a[2], 0, "copy size still zero");
    FCK_EQ(rec[0].a[3], -77, "signed arg2 preserved");
}

/* @leaf 80095808 source installs func_80094CEC on DMA channel 2 via func_800914E0 */
static void test_80095808(void)
{
    LK_FUNC("func_80095808");

    rec_reset();
    gInstallGpuQueueDmaCallback();
    FCK_EQ(rec_count, 1, "exactly one callee call");
    FCK_CHECK(rec_is(0, "func_800914E0"), "callee is the DMA callback registrar");
    FCK_EQ(rec[0].a[0], 2, "DMA channel 2 (GPU/DMA2)");
    FCK_EQ(rec[0].a[1], (s32)(unsigned long)gWaitImageTransferFrame,
           "callback is the func_80094CEC address");
    FCK_EQ(rec[0].seq, 1, "registrar called first and only");

    rec_reset();
    gInstallGpuQueueDmaCallback();
    FCK_EQ(rec_count, 1, "repeat install submits once");
    FCK_EQ(rec[0].a[0], 2, "channel still 2");
    FCK_EQ(rec[0].a[1], (s32)(unsigned long)gWaitImageTransferFrame,
           "callback still func_80094CEC");
}

/* @leaf 8008D784 source calls func_8008DC40 then func_8008DE20 in that order */
static void test_8008D784(void)
{
    LK_FUNC("func_8008D784");

    rec_reset();
    gInitCdDriverChain();
    FCK_EQ(rec_count, 2, "exactly two calls");
    FCK_CHECK(rec_is(0, "func_8008DC40"), "first call is the BIOS B0:0x4C stop-card dispatch");
    FCK_CHECK(rec_is(1, "func_8008DE20"), "second call patches the CD kernel block");
    FCK_EQ(rec[0].seq, 1, "stop-card runs first");
    FCK_EQ(rec[1].seq, 2, "kernel-block patch runs second");
}

/* @leaf 8002078C source calls func_8002036C then func_8002059C in that order */
static void test_8002078C(void)
{
    LK_FUNC("func_8002078C");

    rec_reset();
    gReleaseCardEventServices();
    FCK_EQ(rec_count, 2, "exactly two calls");
    FCK_CHECK(rec_is(0, "func_8002036C"), "first call releases the MC events");
    FCK_CHECK(rec_is(1, "func_8002059C"), "second call releases the MC callback");
    FCK_EQ(rec[0].seq, 1, "events released first");
    FCK_EQ(rec[1].seq, 2, "callback released second");
}

/* @leaf 8008C9E0 source ORs 0x401 into COP0 status $12; the register is trap-emulated because qemu-user raises SIGILL on mfc0/mtc0 */
static void test_8008C9E0(void)
{
    u32 base, after;
    s32 before, delta;

    LK_FUNC("func_8008C9E0");
    FCK_EQ(trap_installed, 1, "SIGILL COP0 trap installed");

    /* 0x401 = bit 0 (IE, interrupt enable) | bit 10 (IM2). The unit's
     * mfc0/ori 0x401/mtc0 is an OR, so the result is always old | 0x401 and
     * bits already set survive unchanged. */
    plat_wr_status(0x1234);
    base = plat_rd_status();
    FCK_EQ(base, 0x1234, "emulated status round-trips the written value");
    before = trap_count;
    gEnableCpuInterrupts();
    delta = trap_count - before;      /* measured before the read-back, which traps too */
    after = plat_rd_status();
    FCK_EQ(delta, 2, "unit traps exactly twice (one mfc0, one mtc0)");
    FCK_EQ(after, base | 0x401, "status is exactly old | 0x401");
    FCK_EQ(after, 0x1635, "0x1234 | 0x401 = 0x1635");

    plat_wr_status(0xFFFFFBFEu);       /* every bit set except 0 and 10 */
    base = plat_rd_status();
    FCK_EQ(base, (s32)0xFFFFFBFE, "all-ones-minus-mask round-trips");
    gEnableCpuInterrupts();
    after = plat_rd_status();
    FCK_EQ(after, (s32)0xFFFFFFFF, "all other bits preserved by the OR");
    FCK_EQ(after, base | 0x401, "still exactly old | 0x401");

    plat_wr_status(0);
    gEnableCpuInterrupts();
    FCK_EQ(plat_rd_status(), 0x401, "from zero the status becomes exactly 0x401");
    FCK_EQ(trap_bad, 0, "no undecodable COP0 instruction trapped");
}

int main(void)
{
    plat_trap_install();
    test_800951D8();
    test_80094A18();
    test_80095808();
    test_8008D784();
    test_8002078C();
    test_8008C9E0();
    return lk_done("leaf_plat_r7");
}
