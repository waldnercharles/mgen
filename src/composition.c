#include "composition.h"
#include "sequencer.h"
#include "engine_fluid.h"
#include "engine_csound.h"
#include "engine_pd.h"

#include <stdlib.h>
#include <string.h>

/* ================================================================
 *  Music-theory constants
 * ================================================================ */

/*  I – V – vi – IV  in C major (one chord per bar, four-bar loop)
 *  MIDI root pitches anchored around octave 4  */
#define PROGRESSION_LEN 4

static const int CHORD_ROOT[PROGRESSION_LEN] = {60, 67, 57, 65};
/*                                                C4  G4  A3  F4  */

/* 0 = major, 1 = minor */
static const int CHORD_TYPE[PROGRESSION_LEN]  = { 0,  0,  1,  0};

/* Intervals (semitones from root) for major and minor triads + octave */
static const int MAJ_IVLS[] = {0, 4, 7, 12, 16};
static const int MIN_IVLS[] = {0, 3, 7, 12, 15};

/* C major scale — offsets from C */
static const int SCALE[]    = {0, 2, 4, 5, 7, 9, 11};
#define SCALE_LEN 7

/* ================================================================
 *  General MIDI percussion note numbers (channel 9)
 * ================================================================ */
#define MIDI_KICK    36
#define MIDI_SNARE   38
#define MIDI_HIHAT_C 42   /* closed */
#define MIDI_HIHAT_O 46   /* open   */
#define MIDI_CLAP    39

/* ================================================================
 *  Simple xorshift PRNG  (deterministic, good enough for music)
 * ================================================================ */
static uint32_t rng_state = 0xDEADBEEF;

static uint32_t rng_next(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static float rng_f(void) {
    return (float)(rng_next() & 0x00FFFFFFu) / (float)0x00FFFFFFu;
}

/* ================================================================
 *  Markov melody
 *
 *  Rows = current scale degree (0-6)
 *  Cols = next scale degree   (0-6)
 *  Rows sum to 1.0
 * ================================================================ */
static const float MARKOV[7][7] = {
 /* to→  0      1      2      3      4      5      6   */
 /* 0 */ {0.05f, 0.15f, 0.25f, 0.08f, 0.28f, 0.10f, 0.09f},
 /* 1 */ {0.18f, 0.04f, 0.30f, 0.14f, 0.16f, 0.12f, 0.06f},
 /* 2 */ {0.12f, 0.22f, 0.04f, 0.26f, 0.18f, 0.10f, 0.08f},
 /* 3 */ {0.10f, 0.12f, 0.18f, 0.04f, 0.32f, 0.14f, 0.10f},
 /* 4 */ {0.24f, 0.06f, 0.14f, 0.14f, 0.04f, 0.28f, 0.10f},
 /* 5 */ {0.14f, 0.10f, 0.10f, 0.12f, 0.22f, 0.04f, 0.28f},
 /* 6 */ {0.36f, 0.08f, 0.10f, 0.06f, 0.14f, 0.22f, 0.04f},
};

static int markov_next(int current) {
    float r   = rng_f();
    float cum = 0.0f;
    for (int i = 0; i < SCALE_LEN; i++) {
        cum += MARKOV[current][i];
        if (r <= cum) return i;
    }
    return 0;
}

/* ================================================================
 *  Voice state
 * ================================================================ */

/* FluidSynth – bass (ch 1) */
static int bass_note = -1;

/* FluidSynth – chord stabs (ch 0), up to 4 notes */
static int chord_notes[4] = {-1, -1, -1, -1};

/* Csound – FM lead melody */
static int melody_degree = 0;
static int melody_note   = -1;

/* libpd – detuned pad */
static int pad_note = -1;

/* ================================================================
 *  Helpers
 * ================================================================ */

static int current_chord_idx(uint64_t tick) {
    return (int)((tick / TICKS_PER_BAR) % PROGRESSION_LEN);
}

/* Check if step (0-15) is in a null-terminated step list */
static int has_step(const int *steps, int step) {
    for (int i = 0; steps[i] >= 0; i++)
        if (steps[i] == step) return 1;
    return 0;
}

/* ================================================================
 *  16-step drum patterns  (each step = TICKS_PER_BEAT/4 = 12 ticks)
 * ================================================================ */

/* Four-on-the-floor kick + ghost on 3.5 */
static const int KICK_STEPS[]   = { 0,  8,  -1};
/* Snare on 2 & 4 */
static const int SNARE_STEPS[]  = { 4, 12,  -1};
/* Eighth-note hi-hats */
static const int HIHAT_STEPS[]  = { 0,  2,  4,  6,  8, 10, 12, 14, -1};
/* Open hi-hat on the "and" of 2 and 4 */
static const int OPENH_STEPS[]  = { 6, 14,  -1};

/* ================================================================
 *  Init
 * ================================================================ */

void composition_init(void) {
    rng_state    = 42;
    melody_degree = 0;
    bass_note = melody_note = pad_note = -1;
    memset(chord_notes, -1, sizeof(chord_notes));
}

/* ================================================================
 *  Main tick handler  (called from audio thread — keep it lean)
 * ================================================================ */

void composition_on_tick(uint64_t tick) {

    int   chord_idx  = current_chord_idx(tick);
    int   chord_root = CHORD_ROOT[chord_idx];
    int   chord_type = CHORD_TYPE[chord_idx];
    const int *ivls  = (chord_type == 0) ? MAJ_IVLS : MIN_IVLS;

    uint64_t tick_in_bar    = tick  % TICKS_PER_BAR;
    uint64_t tick_in_phrase = tick  % TICKS_PER_PHRASE;
    uint64_t beat           = tick_in_bar / TICKS_PER_BEAT;
    uint64_t tick_in_beat   = tick_in_bar % TICKS_PER_BEAT;

    /* 16th-note step (0-15) within the bar, and offset within that step */
    int step16          = (int)(tick_in_bar / (TICKS_PER_BEAT / 4));
    int tick_in_step16  = (int)(tick_in_bar % (TICKS_PER_BEAT / 4));

    /* --------------------------------------------------------
     *  DRUMS  (FluidSynth, ch 9 = General MIDI percussion)
     * -------------------------------------------------------- */
    if (tick_in_step16 == 0) {

        if (has_step(KICK_STEPS, step16)) {
            /* Slight velocity variation for feel */
            int vel = (step16 == 0) ? 110 : 95;
            engine_fluid_note_on(9, MIDI_KICK, vel);
        }

        if (has_step(SNARE_STEPS, step16)) {
            int vel = 90 + (int)(rng_f() * 15.0f);
            engine_fluid_note_on(9, MIDI_SNARE, vel);
        }

        if (has_step(OPENH_STEPS, step16)) {
            engine_fluid_note_off(9, MIDI_HIHAT_C);
            engine_fluid_note_on (9, MIDI_HIHAT_O, 70 + (int)(rng_f() * 10.0f));
        } else if (has_step(HIHAT_STEPS, step16)) {
            engine_fluid_note_off(9, MIDI_HIHAT_O);
            engine_fluid_note_on (9, MIDI_HIHAT_C, 55 + (int)(rng_f() * 15.0f));
        }
    }

    /* --------------------------------------------------------
     *  BASS  (FluidSynth, ch 1)
     *
     *  Beat 1: root  |  Beat 3: fifth  |  Beat 2/4: rest or passing
     * -------------------------------------------------------- */
    if (tick_in_beat == 0) {

        int new_bass = -1;

        if (beat == 0) {
            new_bass = chord_root - 12;          /* root, lower octave */
        } else if (beat == 2) {
            new_bass = chord_root - 12 + ivls[2]; /* fifth */
        } else if (beat == 1 && rng_f() < 0.5f) {
            new_bass = chord_root - 12 + ivls[1]; /* third (passing tone) */
        }

        if (new_bass >= 0) {
            if (bass_note >= 0) engine_fluid_note_off(1, bass_note);
            bass_note = new_bass;
            engine_fluid_note_on(1, bass_note, 85 + (int)(rng_f() * 10.0f));
        }
    }

    /* Bass note off a little before the next beat for a detached feel */
    if (tick_in_beat == TICKS_PER_BEAT - 6 && bass_note >= 0) {
        engine_fluid_note_off(1, bass_note);
        /* Don't clear bass_note here so the "if new_bass" guard still works */
    }

    /* --------------------------------------------------------
     *  CHORD STABS  (FluidSynth, ch 0)
     *
     *  Attack on the downbeat of each new bar, short staccato.
     *  Occasionally add a syncopated stab on beat 3.
     * -------------------------------------------------------- */

    /* New bar: play the chord */
    if (tick_in_bar == 0) {
        for (int v = 0; v < 4; v++) {
            if (chord_notes[v] >= 0)
                engine_fluid_note_off(0, chord_notes[v]);
        }
        chord_notes[0] = chord_root;
        chord_notes[1] = chord_root + ivls[1];   /* third */
        chord_notes[2] = chord_root + ivls[2];   /* fifth */
        chord_notes[3] = chord_root + 12;        /* octave */

        int vel = 68 + (int)(rng_f() * 16.0f);
        for (int v = 0; v < 4; v++)
            engine_fluid_note_on(0, chord_notes[v], vel);
    }

    /* Staccato: lift chord after ~3/4 of a beat */
    if (tick_in_bar == (uint64_t)(TICKS_PER_BEAT * 3 / 4)) {
        for (int v = 0; v < 4; v++) {
            if (chord_notes[v] >= 0)
                engine_fluid_note_off(0, chord_notes[v]);
        }
    }

    /* Optional syncopated stab on beat 3 (every other phrase) */
    if (beat == 2 && tick_in_beat == 0 &&
        ((tick / TICKS_PER_BAR) % 2 == 1)) {

        int vel = 58 + (int)(rng_f() * 12.0f);
        for (int v = 0; v < 4; v++)
            if (chord_notes[v] >= 0)
                engine_fluid_note_on(0, chord_notes[v], vel);
    }
    if (beat == 2 &&
        tick_in_beat == (uint64_t)(TICKS_PER_BEAT * 3 / 4) &&
        ((tick / TICKS_PER_BAR) % 2 == 1)) {
        for (int v = 0; v < 4; v++)
            if (chord_notes[v] >= 0)
                engine_fluid_note_off(0, chord_notes[v]);
    }

    /* --------------------------------------------------------
     *  FM LEAD MELODY  (Csound)
     *
     *  One note per half-beat via Markov chain over scale.
     *  Notes are duration-based in Csound; no explicit note-off needed.
     * -------------------------------------------------------- */
    if (tick_in_beat % (TICKS_PER_BEAT / 2) == 0) {

        /* ~75% note density  (rests give the melody breathing room) */
        if (rng_f() < 0.75f) {

            int next_degree = markov_next(melody_degree);

            /* 40% chance to snap to a chord tone for better consonance */
            int is_chord_tone = 0;
            for (int i = 0; i < 3; i++) {
                if ((SCALE[next_degree] % 12) == (ivls[i] % 12)) {
                    is_chord_tone = 1;
                    break;
                }
            }
            if (!is_chord_tone && rng_f() < 0.4f) {
                static const int root_third_fifth[] = {0, 2, 4};
                next_degree = root_third_fifth[rng_next() % 3];
            }

            melody_degree = next_degree;

            /* Place melody in octave 5 (above chord stabs in octave 4) */
            int base_oct = (chord_root / 12) * 12 + 12;
            melody_note  = base_oct + SCALE[melody_degree];

            /* Constrain to a singable range */
            while (melody_note < 64) melody_note += 12;
            while (melody_note > 86) melody_note -= 12;

            engine_csound_note_on(0, melody_note, 75 + (int)(rng_f() * 20.0f));
        }
    }

    /* --------------------------------------------------------
     *  DETUNED PAD  (libpd)
     *
     *  Long sustain, change root every 2 bars.
     * -------------------------------------------------------- */
    if (tick_in_phrase % (TICKS_PER_BAR * 2) == 0) {
        if (pad_note >= 0) engine_pd_note_off(0, pad_note);
        pad_note = chord_root - 12;   /* root, low octave */
        engine_pd_note_on(0, pad_note, 72);
    }

    /* --------------------------------------------------------
     *  Slow BPM drift — subtle human feel
     *  (Uncomment to enable gentle tempo drift ±2 BPM over phrase)
     * -------------------------------------------------------- */
    /*
    if (tick_in_phrase == 0) {
        extern void sequencer_set_bpm(Sequencer *, double);
        // Access global sequencer to nudge BPM (requires exposing it)
    }
    */
}
