// Categories: Platform > Status Polling
#include "game/sio_globals.h"

#include "../../include/game/types.h"

struct StatusState {
    u8 pad[4];
    volatile u16 status;
};

extern struct StatusState *gSio0RegBasePtr __asm__("D_8009C78C");
void gWaitSio0TxReady(void) __asm__("func_8008AE44");


/**
 * @brief Waits until the SIO0 status register reports TX ready (bit 1 set).
 *
 * Polls gSio0RegBasePtr->status & 2 in a loop with no timeout or other exit condition.
 *
 * @param void No parameters.
 * @return void.
 *
 * @par Globals
 * D_8009C78C points to the SIO0 register block; the u16 status field sits at offset 4
 * (retail JOY_STAT 0x1F801044, whose bit 1 is the TX-ready flag per psx-spx).
 *
 * @par Calls
 * None.
 *
 * @par Side effects
 * Repeated volatile reads; may wait indefinitely if the bit never sets.
 *
 * @par Callers
 * func_8008A6CC (0x8008A870), func_8008BA34 (0x8008BD44).
 */
void gWaitSio0TxReady(void)
{
    while ((gSio0RegBasePtr->status & 2) == 0) {
    }
}
