#include "engine_pd.h"
#include "z_libpd.h"
#include <stdio.h>
#include <string.h>

static void *g_patch     = NULL;
static int   g_blocksize = 64;   /* libpd_blocksize() — almost always 64 */

/* Interleaved stereo output buffer.
 * Max size: BLOCK_SIZE * AUDIO_CHANNELS = 512 * 2 = 1024 floats */
static float g_out_buf[BLOCK_SIZE * AUDIO_CHANNELS];

int engine_pd_init(const char *patch_dir, const char *patch_name) {

    libpd_init();

    if (libpd_init_audio(/*inchannels=*/0,
                         /*outchannels=*/AUDIO_CHANNELS,
                         SAMPLE_RATE) != 0) {
        fprintf(stderr, "[libpd] failed to init audio\n");
        return -1;
    }

    g_patch = libpd_openfile(patch_name, patch_dir);
    if (!g_patch) {
        fprintf(stderr, "[libpd] failed to open %s/%s\n",
                patch_dir, patch_name);
        return -1;
    }

    /* Enable DSP */
    libpd_start_message(1);
    libpd_add_float(1.0f);
    libpd_finish_message("pd", "dsp");

    g_blocksize = libpd_blocksize();

    printf("[libpd] ready  (blocksize=%d, patch=%s/%s)\n",
           g_blocksize, patch_dir, patch_name);
    return 0;
}

void engine_pd_shutdown(void) {
    if (g_patch) {
        libpd_closefile(g_patch);
        g_patch = NULL;
    }
}

void engine_pd_note_on(int channel, int pitch, int velocity) {
    libpd_noteon(channel, pitch, velocity);
}

void engine_pd_note_off(int channel, int pitch) {
    libpd_noteon(channel, pitch, 0);  /* velocity=0 is note-off in MIDI */
}

void engine_pd_render(float *left, float *right, int nframes) {
    if (!g_patch) {
        memset(left,  0, sizeof(float) * (size_t)nframes);
        memset(right, 0, sizeof(float) * (size_t)nframes);
        return;
    }

    /* libpd_process_float renders (ticks * blocksize) samples.
     * BLOCK_SIZE (512) / blocksize (64) = 8 ticks exactly.        */
    int ticks = nframes / g_blocksize;
    if (ticks < 1) ticks = 1;

    libpd_process_float(ticks, /*inbuf=*/NULL, g_out_buf);

    /* De-interleave L/R */
    int samples = ticks * g_blocksize;
    int copy    = (samples < nframes) ? samples : nframes;

    for (int i = 0; i < copy; i++) {
        left [i] = g_out_buf[i * 2];
        right[i] = g_out_buf[i * 2 + 1];
    }
    /* Zero-fill any remainder (only if nframes wasn't a multiple) */
    for (int i = copy; i < nframes; i++) {
        left[i] = right[i] = 0.0f;
    }
}
