#include "sequencer.h"
#include "engine.h"  /* SAMPLE_RATE */

void sequencer_init(Sequencer *s, double bpm) {
    s->tick               = 0;
    s->fractional_samples = 0.0;
    sequencer_set_bpm(s, bpm);
}

void sequencer_set_bpm(Sequencer *s, double bpm) {
    s->bpm = bpm;
    double ticks_per_second  = bpm * TICKS_PER_BEAT / 60.0;
    s->samples_per_tick      = (double)SAMPLE_RATE / ticks_per_second;
}

void sequencer_advance(Sequencer *s, int nframes,
                       void (*on_tick)(uint64_t tick)) {
    s->fractional_samples += (double)nframes;
    while (s->fractional_samples >= s->samples_per_tick) {
        s->fractional_samples -= s->samples_per_tick;
        if (on_tick) on_tick(s->tick);
        s->tick++;
    }
}
