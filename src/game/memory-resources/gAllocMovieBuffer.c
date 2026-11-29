// Categories: Resources > Memory Management | Resources > Movie Playback
#include "game/types.h"

void gAllocMemory(s32 arg0, s32 arg1) __asm__("func_80017EBC");
void gAllocMovieBuffer(s32 arg0) __asm__("func_8008799C");


/**
 * @brief Allocates a movie playback buffer of arg0 bytes via mode-2 free-range search.
 *
 * @param arg0 Buffer size in bytes.
 * @return The pointer func_80017EBC leaves in $v0; the C body is typed void, and the
 *         callers declare it as returning a pointer and read $v0.
 *
 * @par Calls
 * func_80017EBC gAllocMemory(arg0, 2).
 *
 * @par Side effects
 * Allocates arg0 bytes in the tag-2 free-range heap.
 *
 * @par Callers
 * Confirmed: gOpenVideoLayer (func_80087EA0) for the decode, stream-ring, audio and VLC
 * buffers (D_8009F4E4, gMovieStreamBuffer, gMovieAudioBlock, D_8009F4FC, D_8009F500) and
 * gPlayVideoFile (func_80088120) for its 16/8-bit frame buffers.
 */
void gAllocMovieBuffer(s32 arg0) {
    gAllocMemory(arg0, 2);
    return;
}
