#pragma once

/* ---------------------------------------------------------------
 *  engine_csound.h  —  Csound wrapper (FM lead synthesizer)
 *
 *  Notes are triggered with a built-in duration so that no
 *  explicit note-off is required. The CSD file (assets/lead.csd)
 *  defines the FM instrument and its amplitude envelope.
 * --------------------------------------------------------------- */

#include "engine.h"

int  engine_csound_init    (const char *csd_path);
void engine_csound_shutdown(void);

/* Trigger a note.  Duration is fixed inside the CSD instrument.
 * channel is currently unused but reserved for multi-instr routing. */
void engine_csound_note_on (int channel, int pitch, int velocity);
void engine_csound_note_off(int channel, int pitch); /* no-op for now */

/* Render nframes into separate left/right buffers.
 * Processes in ksmps=64 blocks internally. */
void engine_csound_render  (float *left, float *right, int nframes);
