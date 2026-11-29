// Categories: Platform > Assembly
/* Handwritten function */
/**
 * @brief Handwritten assembly entry point emitted as two raw words.
 *
 * Emits .word 0x19097350 followed by .word 0x004162B3 with instruction
 * reordering disabled. The first word bit-decodes as `blez $t0, +0x7350`
 * (opcode 6, rs 8, offset 0x7350); the second word occupies its delay slot.
 * The intended role of the pair is not established by the source.
 *
 * @par Globals
 * No D_800xxxxx globals are named in the source.
 *
 * @par Calls
 * No callees are emitted.
 *
 * @par Side effects
 * Not established by the source.
 *
 * @par Callers
 * Unknown: no direct callers are identified in the decompiled tree.
 */
__asm__(
    ".set noreorder\n"
    ".globl func_80095870\n"
    ".ent func_80095870\n"
    "func_80095870:\n"
    ".word 0x19097350\n"
    ".word 0x004162B3\n"
    ".end func_80095870\n"
    ".set reorder\n"
);
