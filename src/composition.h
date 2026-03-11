#pragma once

/* ---------------------------------------------------------------
 *  composition.h  —  Generative composition layer
 *
 *  Drives four engines in parallel:
 *
 *    FluidSynth  ch 0  — piano / Rhodes comping (chord stabs)
 *    FluidSynth  ch 1  — fingered bass
 *    FluidSynth  ch 9  — drum kit (General MIDI percussion channel)
 *    Csound           — FM lead melody (Markov chain over scale)
 *    libpd            — detuned pad texture
 * --------------------------------------------------------------- */

#include <stdint.h>

/* Call after all engines have been successfully initialised. */
void composition_init(void);

/* Called by the sequencer for every elapsed tick (inside audio thread). */
void composition_on_tick(uint64_t tick);
