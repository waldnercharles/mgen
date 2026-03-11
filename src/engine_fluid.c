#include "engine_fluid.h"
#include <fluidsynth.h>
#include <stdio.h>
#include <string.h>

static fluid_settings_t *g_settings = NULL;
static fluid_synth_t    *g_synth    = NULL;

int engine_fluid_init(const char *sf_path) {

    g_settings = new_fluid_settings();
    if (!g_settings) {
        fprintf(stderr, "[FluidSynth] failed to create settings\n");
        return -1;
    }

    /* Pull mode: we drive the audio manually in the miniaudio callback */
    fluid_settings_setnum(g_settings, "synth.sample-rate",  (double)SAMPLE_RATE);
    fluid_settings_setint(g_settings, "synth.polyphony",     64);
    fluid_settings_setint(g_settings, "synth.reverb.active", 1);
    fluid_settings_setint(g_settings, "synth.chorus.active", 1);
    /* Suppress FluidSynth's own audio driver */
    fluid_settings_setstr(g_settings, "audio.driver",       "none");

    g_synth = new_fluid_synth(g_settings);
    if (!g_synth) {
        fprintf(stderr, "[FluidSynth] failed to create synth\n");
        return -1;
    }

    if (fluid_synth_sfload(g_synth, sf_path, /*reset_presets=*/1) == FLUID_FAILED) {
        fprintf(stderr, "[FluidSynth] failed to load soundfont: %s\n", sf_path);
        return -1;
    }

    /* ---- Assign instruments ----
     *
     *  Ch  0  — Rhodes / Electric Piano   (program 4)
     *  Ch  1  — Fingered Bass             (program 33)
     *  Ch  9  — Drum kit (GM percussion — no program needed)
     */
    fluid_synth_program_change(g_synth, 0,  4);   /* Rhodes          */
    fluid_synth_program_change(g_synth, 1, 33);   /* Fingered Bass   */
    /* Channel 9 always maps to percussion in GM soundfonts */

    printf("[FluidSynth] ready  (SF2: %s)\n", sf_path);
    return 0;
}

void engine_fluid_shutdown(void) {
    if (g_synth)    delete_fluid_synth(g_synth);
    if (g_settings) delete_fluid_settings(g_settings);
    g_synth    = NULL;
    g_settings = NULL;
}

void engine_fluid_note_on(int channel, int pitch, int velocity) {
    if (g_synth)
        fluid_synth_noteon(g_synth, channel, pitch, velocity);
}

void engine_fluid_note_off(int channel, int pitch) {
    if (g_synth)
        fluid_synth_noteoff(g_synth, channel, pitch);
}

void engine_fluid_render(float *left, float *right, int nframes) {
    if (!g_synth) {
        memset(left,  0, sizeof(float) * (size_t)nframes);
        memset(right, 0, sizeof(float) * (size_t)nframes);
        return;
    }
    /* Write non-interleaved float32 */
    fluid_synth_write_float(g_synth, nframes,
                            left,  0, 1,
                            right, 0, 1);
}

void engine_fluid_set_program(int channel, int bank, int program) {
    if (!g_synth) return;
    fluid_synth_bank_select   (g_synth, channel, bank);
    fluid_synth_program_change(g_synth, channel, program);
}
