void gReserveScratchBuffer(void) __asm__("func_8004F08C");

// Categories: Utilities > Stub
/**
 * @brief Reserves a 16-byte local scratch buffer via an empty assembly statement.
 *
 * The buffer is passed as an input operand to a volatile inline asm statement that contains
 * no instructions, so the call changes no state but still reserves the stack space in the
 * retail layout.
 *
 * @param void No parameters.
 * @return void.
 *
 * @par Globals
 * None.
 *
 * @par Calls
 * None.
 *
 * @par Side effects
 * None.
 *
 * @par Callers
 * None: no direct call sites in asm/us/main.s.
 */
void gReserveScratchBuffer(void)
{
    char b[16];
    __asm__ __volatile__("" : : "r"(b));
}
