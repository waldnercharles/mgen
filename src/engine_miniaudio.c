/* Pull in the entire miniaudio implementation exactly once */
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#include "engine_miniaudio.h"
#include "engine.h"
#include "engine_fluid.h"
#include "engine_csound.h"
#include "engine_pd.h"
#include "sequencer.h"
#include "composition.h"

#include <stdio.h>
#include <string.h>

/* ------------------------------------------------------------------ */

static ma_device  g_device;
static Sequencer  g_sequencer;

/* Per-engine temp render buffers (stack-allocated inside callback) */
/* Using static so they don't blow the stack on embedded targets      */
static float s_fl[BLOCK_SIZE], s_fr[BLOCK_SIZE];   /* FluidSynth   */
static float s_cl[BLOCK_SIZE], s_cr[BLOCK_SIZE];   /* Csound       */
static float s_pl[BLOCK_SIZE], s_pr[BLOCK_SIZE];   /* libpd        */

/* ------------------------------------------------------------------ */

static void data_callback(ma_device  *device,
                          void       *pOutput,
                          const void *pInput,
                          ma_uint32   frameCount) {
    (void)device;
    (void)pInput;

    float *out = (float *)pOutput;
    int    n   = (int)frameCount;

    /* 1. Advance sequencer; composition_on_tick fires note events */
    sequencer_advance(&g_sequencer, n, composition_on_tick);

    /* 2. Render each engine into its own L/R buffers */
    engine_fluid_render (s_fl, s_fr, n);
    engine_csound_render(s_cl, s_cr, n);
    engine_pd_render    (s_pl, s_pr, n);

    /* 3. Mix and write interleaved stereo with soft-clip limiter
     *
     *  Per-engine gain staging:
     *    FluidSynth  0.55  — sampled instruments, loudest source
     *    Csound      0.50  — FM lead, needs some headroom
     *    libpd       0.35  — pad texture, sits low in the mix
     *
     *  Final headroom factor: 0.80  (avoids inter-engine summing clips)  */
    for (ma_uint32 i = 0; i < frameCount; i++) {
        float l = s_fl[i] * 0.55f + s_cl[i] * 0.50f + s_pl[i] * 0.35f;
        float r = s_fr[i] * 0.55f + s_cr[i] * 0.50f + s_pr[i] * 0.35f;

        l *= 0.80f;
        r *= 0.80f;

        /* Soft tanh-like clip: x / (1 + |x|) */
        l = l / (1.0f + (l > 0 ? l : -l));
        r = r / (1.0f + (r > 0 ? r : -r));

        out[i * 2]     = l;
        out[i * 2 + 1] = r;
    }
}

/* ------------------------------------------------------------------ */

int miniaudio_engine_init(void) {

    sequencer_init(&g_sequencer, 120.0);

    ma_device_config cfg = ma_device_config_init(ma_device_type_playback);
    cfg.playback.format    = ma_format_f32;
    cfg.playback.channels  = AUDIO_CHANNELS;
    cfg.sampleRate         = SAMPLE_RATE;
    cfg.dataCallback       = data_callback;
    cfg.periodSizeInFrames = BLOCK_SIZE;

    if (ma_device_init(NULL, &cfg, &g_device) != MA_SUCCESS) {
        fprintf(stderr, "[miniaudio] failed to init device\n");
        return -1;
    }
    if (ma_device_start(&g_device) != MA_SUCCESS) {
        fprintf(stderr, "[miniaudio] failed to start device\n");
        ma_device_uninit(&g_device);
        return -1;
    }

    printf("[miniaudio] device open  (%d Hz, %d ch, %d frames/block)\n",
           SAMPLE_RATE, AUDIO_CHANNELS, BLOCK_SIZE);
    return 0;
}

void miniaudio_engine_shutdown(void) {
    ma_device_stop  (&g_device);
    ma_device_uninit(&g_device);
}

void miniaudio_engine_sleep_ms(int ms) {
    ma_sleep((ma_uint32)ms);
}
