// Categories: Platform > CD-ROM > Control
#include "game/cdrom_globals.h"

typedef unsigned char u8;
typedef unsigned int u32;
extern volatile u8 *gCdromParameterPtr __asm__("D_8009CB74");
extern volatile u8 *gCdromRequestStatusPtr __asm__("D_8009CB78");
extern volatile u8 *gCdromIndexStatusPtr __asm__("D_8009CB6C");
extern u32 *gComAccessDelayPtr __asm__("D_8009CB7C");
extern volatile u8 gCdStateBytes[] __asm__("D_8009CB84");
void gResetCdHardware(void) __asm__("func_8008F6D8");


/**
 * @brief Resets the CD-ROM hardware: acknowledges pending interrupt bits, resets the software CD state and the bus delay.
 *
 * Selects CD register bank 1, then loops while the request register has any of bits 0..2 set,
 * acknowledging each iteration with a write of 7 to the request and parameter registers.
 * Afterwards resets the software state bytes D_8009CB84 to {2, 0, 0}, selects bank 0, clears
 * the request register and writes 0x1325 to the COM access delay register.
 *
 * @param void No parameters.
 * @return void.
 *
 * @par Globals
 * D_8009CB6C (index/status), D_8009CB74 (parameter), D_8009CB78 (request) and D_8009CB7C (COM
 * delay) are MMIO register pointers (retail targets 0x1F801800/02/03 and 0x1F801020);
 * D_8009CB84 is the 3-byte software CD state.
 *
 * @par Calls
 * None.
 *
 * @par Side effects
 * Writes the CD-ROM MMIO registers through the pointer globals, D_8009CB84[0..2] and the COM
 * delay word.
 *
 * @par Callers
 * func_8008E0B8 (0x8008E0C0), func_8008ECFC (0x8008EE20), func_8008EF7C (0x8008F0A0),
 * func_8008F244 (0x8008F4FC), func_8008FAC8 (0x8008FBCC).
 */
void gResetCdHardware(void)
{
    *gCdromIndexStatusPtr = 1;
    while (*gCdromRequestStatusPtr & 7) {
        *gCdromIndexStatusPtr = 1;
        *gCdromRequestStatusPtr = 7;
        *gCdromParameterPtr = 7;
    }
    {
        register volatile u8 *state __asm__("$3") = gCdStateBytes;
        register volatile u8 *port __asm__("$4");
        state[2] = 0;
        state[1] = state[2];
        port = gCdromIndexStatusPtr;
        __asm__("" : "+r"(state), "+r"(port));
        state[0] = 2;
        *port = 0;
    }
    *gCdromRequestStatusPtr = 0;
    *gComAccessDelayPtr = 0x1325;
}
