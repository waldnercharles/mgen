#pragma once

/* ---------------------------------------------------------------
 *  engine_miniaudio.h  —  Audio I/O backbone (miniaudio)
 *
 *  This is the central hub. The miniaudio device callback:
 *    1. Advances the sequencer
 *    2. Fires composition events (note_on / note_off) per tick
 *    3. Renders FluidSynth, Csound, and libpd into temp buffers
 *    4. Mixes and writes to hardware output
 * --------------------------------------------------------------- */

int  miniaudio_engine_init    (void);
void miniaudio_engine_shutdown(void);

/* Millisecond sleep — call this in the main loop */
void miniaudio_engine_sleep_ms(int ms);
