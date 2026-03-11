#pragma once

/* ---------------------------------------------------------------
 *  engine_pd.h  —  libpd (Pure Data embedded) wrapper
 *
 *  Runs the texture.pd patch: a detuned two-oscillator pad that
 *  follows the harmonic root over long sustains.
 * --------------------------------------------------------------- */

#include "engine.h"

/* patch_dir  — directory containing the .pd file (e.g. "assets")
 * patch_name — filename only              (e.g. "texture.pd")   */
int  engine_pd_init    (const char *patch_dir, const char *patch_name);
void engine_pd_shutdown(void);

/* MIDI-style note events sent into the running patch via libpd_noteon */
void engine_pd_note_on (int channel, int pitch, int velocity);
void engine_pd_note_off(int channel, int pitch);

/* Render nframes of stereo output (libpd processes in 64-sample blocks) */
void engine_pd_render  (float *left, float *right, int nframes);
