// Categories: Graphics > Display Setup | Graphics > Fade Layers
#include "game/types.h"

extern s8 gSelectedLayer __asm__("D_8009F224");
extern u8 gDisplayEnabled __asm__("D_8009F608");
extern void gSelectFadeLayer(s32, u8) __asm__("func_8001C088");
void gFlipDisplayLayer(void) __asm__("func_8001BFA8");

/**
 * @brief Flips to the other display buffer.
 *
 * @return Nothing.
 *
 * @par Globals
 * Reads gSelectedLayer (D_8009F224) and gDisplayEnabled (D_8009F608).
 *
 * @par Control flow
 * Computes (1 - gSelectedLayer) & 0xFF, which swaps layer indices 0 and 1.
 *
 * @par Calls
 * gSelectFadeLayer (func_8001C088) with the alternate index and the current
 * display-enable byte.
 *
 * @par Side effects
 * Delegates layer selection and display setup; it does not write globals itself.
 *
 * @par Confirmed
 * func_8001C088 receives (1 - D_8009F224) & 0xFF and the unchanged
 * display-enable byte D_8009F608.
 *
 * @par Role and path
 * During frame display flipping, func_8001EFF8 uses this wrapper to
 * select the other display/fade layer without changing the enable flag.
 *
 * @par Callers
 * Frame display flipping in func_8001EFF8.
 */

void gFlipDisplayLayer(void)
{
    gSelectFadeLayer((1 - gSelectedLayer) & 0xFF, gDisplayEnabled);
}
