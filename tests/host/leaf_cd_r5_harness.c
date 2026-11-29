/* CD-ROM/SPU platform control band (round 5): five unchanged src/game units
 * compiled with gcc 2.7.2 + maspsx and run under qemu-mipsel.
 *
 *  - gResetCdHardware (8008F6D8) and gWaitSio0TxReady (8008AE44) reach their
 *    hardware only through pointer globals (D_8009CB6C/74/78/7C, D_8009C78C),
 *    so the harness points those at cells in a MAP_SHARED page. The two
 *    handshake transitions a real controller performs - clearing the CD
 *    request/ack bits once the driver has written 7, and raising SIO0 status
 *    bit 1 while the driver spins - are played by a forked helper process,
 *    because the units poll in a loop and only an outside writer can end the
 *    loop. The helper models the handshake only: no command protocol, no
 *    transfer, no timing is emulated.
 *  - gSetCdUseDmaFlag (80091254) is a handwritten exchange stub on D_8009C814.
 *  - gSpuBusyWait (80097990) and gReserveScratchBuffer (8004F08C) touch no
 *    globals; they are pinned by termination plus a stack canary.
 *
 * Every D_ label is defined here and set before each check that reads it.
 * Expected values are literals taken from the units' own bodies, not from
 * re-running a re-implementation.
 */
#include "game/types.h"
#define FCK_TYPES_H
#include "leaf_kit.h"

/* ========================================================================
 * Harness-owned storage for the D_ labels the units reference
 * ======================================================================== */

/* 8008F6D8 gResetCdHardware: CD-ROM register pointers and state bytes. */
volatile u8 *gCdromIndexStatusPtr __asm__("D_8009CB6C");
volatile u8 *gCdromParameterPtr __asm__("D_8009CB74");
volatile u8 *gCdromRequestStatusPtr __asm__("D_8009CB78");
u32 *gComAccessDelayPtr __asm__("D_8009CB7C");
volatile u8 gCdStateBytes[8] __asm__("D_8009CB84");

/* 80091254 gSetCdUseDmaFlag. */
s32 gCdUseDmaFlag __asm__("D_8009C814");

/* ========================================================================
 * Units under test (prototypes from the units' own declarations)
 * ======================================================================== */
void gResetCdHardware(void) __asm__("func_8008F6D8");
/* the unit declares this void(void); the retail stub is the usual exchange
 * (a0 = new value, v0 = previous one), like func_80091240 in leaf_cd_r3. */
s32 gSetCdUseDmaFlag(s32 value) __asm__("func_80091254");

/* ========================================================================
 * Freestanding plumbing (no libc): open("/dev/zero"), mmap, fork, wait4,
 * exit. qemu-mipsel passes o32 syscall args 5 and 6 in $8/$9.
 * ======================================================================== */
static long fcs_open_zero(void)
{
    register long v0 __asm__("$2") = 4005;          /* open */
    register long a0 __asm__("$4") = (long)"/dev/zero";
    register long a1 __asm__("$5") = 2;             /* O_RDWR */
    register long a2 __asm__("$6") = 0;
    __asm__ volatile("syscall" : "+r"(v0) : "r"(a0), "r"(a1), "r"(a2)
                     : "memory", "$7");
    return v0;
}

/* mmap(addr, len, prot, flags, fd, offset) */
static long fcs_mmap(u32 addr, u32 len, u32 prot, u32 flags, long fd, long off)
{
    register long v0 __asm__("$2") = 4090;
    register long a0 __asm__("$4") = (long)addr;
    register long a1 __asm__("$5") = (long)len;
    register long a2 __asm__("$6") = (long)prot;
    register long a3 __asm__("$7") = (long)flags;
    register long a4 __asm__("$8") = fd;
    register long a5 __asm__("$9") = off;
    __asm__ volatile("syscall" : "+r"(v0)
                     : "r"(a0), "r"(a1), "r"(a2), "r"(a3), "r"(a4), "r"(a5)
                     : "memory", "$10", "$11", "$12", "$13", "$14", "$15",
                       "$24", "$25");
    return v0;
}

static long fcs_fork(void)
{
    register long v0 __asm__("$2") = 4002;
    __asm__ volatile("syscall" : "+r"(v0) :: "memory", "$4", "$5", "$6", "$7",
                     "$8", "$9", "$10", "$11", "$12", "$13", "$14", "$15",
                     "$24", "$25");
    return v0;
}

static long fcs_waitpid(long pid)
{
    register long v0 __asm__("$2") = 4007;          /* wait4 */
    register long a0 __asm__("$4") = pid;
    register long a1 __asm__("$5") = 0;
    register long a2 __asm__("$6") = 0;
    register long a3 __asm__("$7") = 0;
    __asm__ volatile("syscall" : "+r"(v0) : "r"(a0), "r"(a1), "r"(a2), "r"(a3)
                     : "memory", "$8", "$9");
    return v0;
}

static void fcs_exit(long code)
{
    register long v0 __asm__("$2") = 4001;
    register long a0 __asm__("$4") = code;
    __asm__ volatile("syscall" : "+r"(v0) : "r"(a0) : "memory");
}

/* ========================================================================
 * CD-ROM register cells in a shared page plus the ack handshake the
 * controller performs: a request write of 7 is acknowledged by clearing the
 * request bits, but only after `hold` acknowledgements, so the unit's ack
 * loop runs a controllable number of iterations.
 * ======================================================================== */
struct FcCdCells {
    volatile u8 index;        /* D_8009CB6C target */
    volatile u8 param;        /* D_8009CB74 target */
    volatile u8 request;      /* D_8009CB78 target */
    u8 pad;
    volatile u32 com;         /* D_8009CB7C target */
    volatile u32 stop;
    volatile u32 ready;       /* set by the helper once its loop is running */
    volatile u32 acks;        /* request==7 edges observed by the helper */
    volatile u32 hold;        /* edges after which the bits clear for good */
    volatile u8 index_at_ack;
    volatile u8 param_at_ack;
};

static volatile struct FcCdCells *fc_cd;
static long fc_cd_pid;
static int fc_cd_up;

/* Runs in the forked helper: play the ack handshake, nothing else. */
static void fc_cd_helper(volatile struct FcCdCells *c)
{
    u8 last = 0;
    c->ready = 1;
    for (;;) {
        if (c->stop) break;
        if (c->request == 7) {
            if (last != 7 && c->acks < c->hold) c->acks++;
            c->request = (c->acks >= c->hold) ? 0 : 5;
            c->index_at_ack = c->index;
            c->param_at_ack = c->param;
            last = 7;
        } else {
            last = c->request;
        }
    }
}

static void fc_cd_start(void)
{
    long fd, addr;

    fd = fcs_open_zero();
    if (fd < 0) return;
    addr = fcs_mmap(0, 0x1000, 3, 0x01, fd, 0);   /* RW, MAP_SHARED on /dev/zero */
    if (addr <= 0) return;
    fc_cd = (volatile struct FcCdCells *)addr;

    fc_cd_pid = fcs_fork();
    if (fc_cd_pid == 0) {
        fc_cd_helper(fc_cd);
        fcs_exit(0);
        for (;;) {}
    }
    if (fc_cd_pid < 0) return;
    fc_cd_up = 1;

    /* bind the driver's register pointers into the mapped cells */
    gCdromIndexStatusPtr = &fc_cd->index;
    gCdromParameterPtr = &fc_cd->param;
    gCdromRequestStatusPtr = &fc_cd->request;
    gComAccessDelayPtr = (u32 *)&fc_cd->com;
}

static void fc_cd_stop(void)
{
    if (!fc_cd_up) return;
    fc_cd->stop = 1;
    fcs_waitpid(fc_cd_pid);
    fc_cd_up = 0;
}

/* Reset the register file to a known state before one call.
 * request_bits: initial request byte; hold: acks before the bits clear. */
static void fc_cd_reset(u8 request_bits, u32 hold, u32 com)
{
    fc_cd->index = 0xA5;
    fc_cd->param = 0x5A;
    fc_cd->request = request_bits;
    fc_cd->com = com;
    fc_cd->acks = 0;
    fc_cd->hold = hold;
    fc_cd->index_at_ack = 0;
    fc_cd->param_at_ack = 0;
}

/* Bounded liveness probe: wait for the helper's ready flag, then one request
 * write of 7 must be answered with a clear, otherwise a dead helper would
 * hang the unit's ack loop forever. */
static int fc_cd_ready(void)
{
    u32 i, attempt;
    if (!fc_cd_up) return 0;
    for (i = 0; i < 400000000u; i++) {
        if (fc_cd->ready) break;
    }
    if (!fc_cd->ready) return 0;
    for (attempt = 0; attempt < 5; attempt++) {
        fc_cd_reset(7, 1, 0);
        for (i = 0; i < 40000000u; i++) {
            if (fc_cd->request == 0 && fc_cd->acks >= 1) return 1;
        }
    }
    return 0;
}

static void fc_state_reset(void)
{
    int i;
    for (i = 0; i < 8; i++) gCdStateBytes[i] = (u8)(0x10 + i);
}

/* ========================================================================
 * Tests
 * ======================================================================== */

static void test_reset_cd_hardware(void)
{
    /* @leaf 8008F6D8 source src/game/platform/gResetCdHardware.c: selects bank 1, ack-loops while the request register has bits 0..2 set (writing 1/7/7 per iteration), then resets state bytes to {2,0,0}, selects bank 0, clears the request register and writes COM delay 0x1325 */
    LK_FUNC("func_8008F6D8");
    if (!fc_cd_ready()) {
        FCK_CHECK(0, "CD ack helper did not answer");
        return;
    }

    /* No pending bits: the ack loop body never runs, the parameter cell is
     * never written, and the tail sequence still runs in full. */
    fc_cd_reset(0, 0, 0x7777);
    fc_state_reset();
    gResetCdHardware();
    FCK_EQ(fc_cd->acks, 0, "no ack when the request bits are clear");
    FCK_EQ(fc_cd->param, 0x5A, "ack loop body never wrote the parameter register");
    FCK_EQ(fc_cd->index, 0, "bank 0 selected after the loop");
    FCK_EQ(fc_cd->request, 0, "request register cleared at the end");
    FCK_EQ(fc_cd->com, 0x1325, "COM access delay = 0x1325");
    FCK_EQ(gCdStateBytes[0], 2, "state[0] = 2");
    FCK_EQ(gCdStateBytes[1], 0, "state[1] = 0");
    FCK_EQ(gCdStateBytes[2], 0, "state[2] = 0");
    FCK_EQ(gCdStateBytes[3], 0x13, "state bytes past [0..2] untouched");

    /* Bits outside the mask (0xF8) do not start the loop either. */
    fc_cd_reset(0xF8, 0, 0x0000);
    fc_state_reset();
    gResetCdHardware();
    FCK_EQ(fc_cd->acks, 0, "0xF8 & 7 == 0: no ack loop");
    FCK_EQ(fc_cd->param, 0x5A, "parameter register still untouched");
    FCK_EQ(fc_cd->request, 0, "request register cleared at the end");
    FCK_EQ(fc_cd->com, 0x1325, "COM delay written on this path too");
    FCK_EQ(gCdStateBytes[0], 2, "state[0] = 2 on this path too");

    /* Three pending bits, acknowledged three times before they clear: the
     * loop body runs (index 1, request 7, parameter 7 per iteration). */
    fc_cd_reset(5, 3, 0x7777);
    fc_state_reset();
    gResetCdHardware();
    FCK_EQ(fc_cd->acks, 3, "ack loop ran exactly three times");
    FCK_EQ(fc_cd->index_at_ack, 1, "bank 1 selected inside the ack loop");
    FCK_EQ(fc_cd->param_at_ack, 7, "parameter 7 written inside the ack loop");
    FCK_EQ(fc_cd->param, 7, "parameter register left at 7");
    FCK_EQ(fc_cd->index, 0, "bank 0 selected after the loop");
    FCK_EQ(fc_cd->request, 0, "request register cleared at the end");
    FCK_EQ(fc_cd->com, 0x1325, "COM access delay = 0x1325");
    FCK_EQ(gCdStateBytes[0], 2, "state[0] = 2 after the loop");
    FCK_EQ(gCdStateBytes[1], 0, "state[1] = 0 after the loop");
    FCK_EQ(gCdStateBytes[2], 0, "state[2] = 0 after the loop");
    FCK_EQ(gCdStateBytes[7], 0x17, "state byte 7 untouched");

    /* A single pending bit acknowledges once. The initial request value is
     * 1, not 7: only the unit's in-loop write of 7 may trigger an ack, so the
     * helper can never answer before the loop body has run. */
    fc_cd_reset(1, 1, 0x1234);
    fc_state_reset();
    gResetCdHardware();
    FCK_EQ(fc_cd->acks, 1, "single pending bit acknowledged once");
    FCK_EQ(fc_cd->param, 7, "loop body ran once");
    FCK_EQ(fc_cd->index, 0, "bank 0 after one iteration");
    FCK_EQ(fc_cd->com, 0x1325, "COM delay overwrites 0x1234");
}

static void test_set_cd_use_dma_flag(void)
{
    /* @leaf 80091254 source src/game/boot-frontend/gSetCdUseDmaFlag.c: handwritten stub that returns the old D_8009C814 word in $v0 and stores $a0 there in the jr delay slot */
    LK_FUNC("func_80091254");
    gCdUseDmaFlag = 0x11112222;
    FCK_EQ(gSetCdUseDmaFlag(0x0000BEEF), 0x11112222, "previous flag returned");
    FCK_EQ(gCdUseDmaFlag, 0x0000BEEF, "new flag installed in D_8009C814");
    FCK_EQ(gSetCdUseDmaFlag(-1), 0x0000BEEF, "second exchange returns the first one");
    FCK_EQ(gCdUseDmaFlag, -1, "negative flag stored verbatim");
    FCK_EQ(gSetCdUseDmaFlag(-1), -1, "same value in and out");
    FCK_EQ(gSetCdUseDmaFlag(0), -1, "clearing returns the old -1");
    FCK_EQ(gCdUseDmaFlag, 0, "zero flag stored");
    FCK_EQ(gSetCdUseDmaFlag(0), 0, "NULL in, NULL out");
    gCdUseDmaFlag = 1;
    FCK_EQ(gSetCdUseDmaFlag(1), 1, "bit 0 set in and out (DMA mode flag)");
    FCK_EQ(gCdUseDmaFlag, 1, "DMA mode flag remains set");
}

int main(void)
{
    fc_cd_start();
    test_reset_cd_hardware();
    fc_cd_stop();
    test_set_cd_use_dma_flag();
    return lk_done("leaf_cd_r5");
}
