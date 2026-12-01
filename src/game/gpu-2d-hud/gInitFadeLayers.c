// Categories: Graphics > Fade Layers | Platform > GPU
#include "game/types.h"

extern u8 gLayerIndex __asm__("D_8009F225");

extern void gSetGpuDrawOffset(s32 arg0) __asm__("func_80091F60");
extern void func_8001BE68(void);
void gInitFadeLayers(void) __asm__("func_8001BF78");

/**
 * @brief Initialises the fade/dimmer layer system with exactly two layers.
 *
 * @return Nothing.
 *
 * @par Globals
 * Writes gLayerIndex (D_8009F225), the number of configured layers.
 *
 * @par Control flow
 * Clears the draw-offset state first, publishes the count, then runs layer setup.
 *
 * @par Calls
 * gSetGpuDrawOffset(0) (func_80091F60), then func_8001BE68().
 *
 * @par Side effects
 * Clears the library draw-offset word via the first call and sets the layer
 * count to two. The setup helper configures the draw and display environments
 * for both layers, including the layer blocks at D_800A06E0.
 *
 * @par Likely role
 * Prepares the two layers used for screen fades: func_8001C088 selects a
 * layer and controls its enable state, func_8001C040 sets its colour,
 * and func_800932F0 uploads the result. Boot sets both to black before
 * the first frame.
 *
 * @par Role and path
 * Boot initialization prepares the fade/display layers by resetting the
 * draw offset, setting the layer count, and populating the layer blocks
 * through func_8001BE68.
 *
 * @par Callers
 * Boot initialization in func_80076EB0 checks the return register even
 * though this wrapper is void. The retail wrapper leaves the zero
 * returned by func_8001BE68 in that register.
 */

void gInitFadeLayers(void)
{
    gSetGpuDrawOffset(0);
    gLayerIndex = 2;
    func_8001BE68();
}
