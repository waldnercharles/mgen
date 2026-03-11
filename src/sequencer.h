#pragma once

/* ---------------------------------------------------------------
 *  sequencer.h  —  Tick-based musical sequencer
 *
 *  At 120 BPM:
 *    ticks/sec = 120 * 48 / 60  = 96
 *    samples/tick = 44100 / 96  ≈ 459.4
 * --------------------------------------------------------------- */

#include <stdint.h>

#define TICKS_PER_BEAT   48
#define BEATS_PER_BAR    4
#define TICKS_PER_BAR    (TICKS_PER_BEAT * BEATS_PER_BAR)   /* 192 */
#define BARS_PER_PHRASE  4
#define TICKS_PER_PHRASE (TICKS_PER_BAR * BARS_PER_PHRASE)  /* 768 */

typedef struct {
    double   bpm;
    double   samples_per_tick;
    double   fractional_samples; /* sub-tick accumulator */
    uint64_t tick;               /* absolute tick counter */
} Sequencer;

void sequencer_init   (Sequencer *s, double bpm);
void sequencer_set_bpm(Sequencer *s, double bpm);

/* Advance by nframes samples.
 * Calls on_tick(tick) for each tick that elapses, where tick is the
 * absolute tick index (starting from 0 on the very first elapsed tick). */
void sequencer_advance(Sequencer *s, int nframes,
                       void (*on_tick)(uint64_t tick));
