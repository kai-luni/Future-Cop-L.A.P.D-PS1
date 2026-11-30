// Categories: Resources > Memory Pools
extern void func_80017C68(int, int, int, int, int, int);
void gResetFixedPools(void) __asm__("func_80077050");


/**
 * @brief Reinitializes the fixed-pool allocator with three empty pools.
 *
 * Takes no parameters and returns no value.
 *
 * @par Globals
 * None accessed directly. The callee resets the heap range table and its
 * count and cursor, and replaces the three fixed-pool pointers.
 *
 * @par Side effects
 * Calls gInitHeapAndFixedPools (func_80017C68) with (8, 0, 8, 0, 8, 0):
 * each of the three size/count pairs requests 8-byte slots and zero slots.
 *
 * @par Callers
 * Confirmed: gGameMain (func_80076A2C), calls at 0x80076ACC (boot before
 * allocating the render workspace) and 0x80076DC4 (before front-end blits).
 */
void gResetFixedPools(void)
{
    func_80017C68(8, 0, 8, 0, 8, 0);
}
