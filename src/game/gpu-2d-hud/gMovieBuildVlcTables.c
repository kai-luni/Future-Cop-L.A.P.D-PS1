// Categories: Graphics > Video Decode Tables | Resources > Movie Playback
#include "game/types.h"

extern u32 gMovieVlcTableA __asm__("D_8009F51C");
extern u32 gMovieVlcTableB __asm__("D_8009F520");
extern u8 gDefaultSymbolTable[] __asm__("D_8009C560");
extern void gBuildMovieVlcTables(u32, u32, void *) __asm__("func_80089A88");

/**
 * @brief Builds the VLC decoding tables in the two saved table blocks.
 *
 * @param arg0 Symbol source (0x60 bytes); null selects the default D_8009C560.
 * @return Nothing.
 *
 * @par Calls
 * func_80089A88 gBuildMovieVlcTables(gMovieVlcTableA, gMovieVlcTableB,
 * arg0 != 0 ? arg0 : D_8009C560); the two globals hold table blocks A and B.
 *
 * @par Side effects
 * None directly; the callee fills the Huffman lookup tables in both blocks.
 *
 * @par Callers
 * Confirmed: gMovieStreamDemux (func_800879DC), on the 0x564C4330 ("VLC0") stream
 * chunk with the chunk payload + 8 as symbol source.
 */
void gMovieBuildVlcTables(void *arg0) __asm__("func_80089A40");

void gMovieBuildVlcTables(void *arg0)
{
    if (arg0 != 0) {
        gBuildMovieVlcTables(gMovieVlcTableA, gMovieVlcTableB, arg0);
    } else {
        gBuildMovieVlcTables(gMovieVlcTableA, gMovieVlcTableB, gDefaultSymbolTable);
    }
}
