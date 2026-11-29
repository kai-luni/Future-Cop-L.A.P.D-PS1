// Categories: Platform > CD-ROM | Resources > Callbacks

void gNoOpCdReadCompletion(void) __asm__("func_8001C60C");

/**
 * @brief Empty completion callback for the CD read path.
 *
 * The body is empty, so the compiled unit is a bare `jr $ra` with a nop in
 * the delay slot: calling it does nothing.
 *
 * @return Nothing.
 *
 * @par Calls
 * None.
 *
 * @par Side effects
 * None: no RAM globals are accessed and no memory is written.
 *
 * @par Callers
 * No direct call or tail jump to this entry in the retail listing;
 * func_8001CE54 (gStartCdFileRead) installs it as the completion callback
 * (st->unk14) when the incoming callback pointer is null.
 */
void gNoOpCdReadCompletion(void)
{
}
