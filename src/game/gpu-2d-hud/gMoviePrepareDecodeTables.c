// Categories: Graphics > Video Decode | Platform > MDEC
#include "game/types.h"

/* gp-relative small data: offsets 0x734 and 0x738 from $gp */
extern s32 gPreallocatedMovieVlcTableA __asm__("D_8009F948");
extern s32 gPreallocatedMovieVlcTableB __asm__("D_8009F94C");

extern void gBuildMovieVlcTables(s32 arg0, s32 arg1, s32 arg2) __asm__("func_80089A88");
extern void gMovieBuildDitherTables(void) __asm__("func_80085F1C");

/**
 * @brief Rebuilds the decoder tables from the two preallocated VLC blocks, then the dither tables.
 *
 * @par Calls
 * func_80089A88 gBuildMovieVlcTables(D_8009F948, D_8009F94C, 0) - the zero third
 * argument selects the default symbol table D_8009C560 in the callee; then
 * func_80085F1C gMovieBuildDitherTables().
 *
 * @par Side effects
 * None directly; both callees fill their tables in place.
 *
 * @par Callers
 * Confirmed: gPrepareAndSubmitFrame (func_800259D8), in the non-UI frame path.
 */
void gMoviePrepareDecodeTables(void) __asm__("func_80086134");

void gMoviePrepareDecodeTables(void)
{
    gBuildMovieVlcTables(gPreallocatedMovieVlcTableA, gPreallocatedMovieVlcTableB, 0);
    gMovieBuildDitherTables();
}
