// Categories: Graphics > Text > Debug Numbers | Platform > Debug
extern void gDrawSevenSegmentChar(int, int, int) __asm__("func_800770A8");
void gDrawDebugHexWord(int x, int y, unsigned int value) __asm__("func_80077278");

/**
 * @brief Prints a 32-bit value as eight hexadecimal digits.
 *
 * @param x Screen x coordinate of the first digit.
 * @param y Screen y coordinate shared by all eight digits.
 * @param value Word to draw, including leading zero digits.
 * @return Nothing.
 *
 * @par Globals
 * None accessed directly.
 *
 * @par Control flow
 * Visits shifts 28 through 0 in steps of four, masks each shifted value to
 * one nibble, and advances x by seven pixels after each digit.
 *
 * @par Calls
 * gDrawSevenSegmentChar (func_800770A8) once per nibble.
 *
 * @par Side effects
 * Issues eight draws through the digit renderer.
 *
 * @par Confirmed
 * Draws gDrawSevenSegmentChar(x, y, (value >> shift) & 15) from the
 * most-significant nibble to the least-significant, with seven pixels
 * between successive digits (the debug font uses an 8-by-8 digit cell).
 *
 * @par Callers
 * Debug screen routines func_8007757C and func_800773D8.
 */

void gDrawDebugHexWord(int x, int y, unsigned int value)
{
    int shift;
    for (shift = 28; shift >= 0; shift -= 4) {
        gDrawSevenSegmentChar(x, y, (value >> shift) & 15);
        x += 7;
    }
}
