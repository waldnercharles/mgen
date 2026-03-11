#pragma once

/* ---------------------------------------------------------------
 *  engine_fluid.h  —  FluidSynth wrapper
 *
 *  Provides sampled instrument playback via SF2 SoundFont.
 *  Rendered audio is pulled in the miniaudio callback.
 * --------------------------------------------------------------- */

#include "engine.h"

int  engine_fluid_init    (const char *soundfont_path);
void engine_fluid_shutdown(void);

void engine_fluid_note_on (int channel, int pitch, int velocity);
void engine_fluid_note_off(int channel, int pitch);

/* Render nframes of stereo audio into separate left/right buffers. */
void engine_fluid_render  (float *left, float *right, int nframes);

/* Optional: change instrument program on a channel.
 *   bank    — usually 0 (or 128 for percussion sets)
 *   program — 0-127, General MIDI program number */
void engine_fluid_set_program(int channel, int bank, int program);
