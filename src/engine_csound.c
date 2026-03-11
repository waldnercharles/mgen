#include "engine_csound.h"
#include <csound/csound.h>
#include <stdio.h>
#include <string.h>

static CSOUND *g_csound = NULL;
static int     g_ksmps  = 64;
static int     g_nchnls = 2;

/* NOTE_DURATION_SEC: duration of each triggered note in seconds.
 * Set to roughly 1 half-beat at 120 BPM = 0.25 s, with a tail.  */
#define NOTE_DURATION_SEC 0.40f

int engine_csound_init(const char *csd_path) {

    g_csound = csoundCreate(NULL);
    if (!g_csound) {
        fprintf(stderr, "[Csound] failed to create instance\n");
        return -1;
    }

    /* Suppress console output from Csound itself */
    csoundSetOption(g_csound, "-d");
    csoundSetOption(g_csound, "--nodisplays");
    csoundSetOption(g_csound, "--nosound");   /* we pull audio manually */

    if (csoundCompileCsd(g_csound, csd_path) != 0) {
        fprintf(stderr, "[Csound] failed to compile: %s\n", csd_path);
        return -1;
    }

    if (csoundStart(g_csound) != 0) {
        fprintf(stderr, "[Csound] failed to start\n");
        return -1;
    }

    g_ksmps  = csoundGetKsmps (g_csound);
    g_nchnls = csoundGetNchnls(g_csound);

    printf("[Csound] ready  (ksmps=%d, nchnls=%d, csd=%s)\n",
           g_ksmps, g_nchnls, csd_path);
    return 0;
}

void engine_csound_shutdown(void) {
    if (g_csound) {
        csoundStop   (g_csound);
        csoundCleanup(g_csound);
        csoundDestroy(g_csound);
        g_csound = NULL;
    }
}

void engine_csound_note_on(int channel, int pitch, int velocity) {
    if (!g_csound) return;
    (void)channel;
    /* Score event: 'i' instr=1, start=0, dur, pitch(MIDI), vel */
    MYFLT params[5] = {
        1.0f,
        0.0f,
        (MYFLT)NOTE_DURATION_SEC,
        (MYFLT)pitch,
        (MYFLT)velocity
    };
    csoundScoreEvent(g_csound, 'i', params, 5);
}

void engine_csound_note_off(int channel, int pitch) {
    /* Notes decay naturally via the envelope in lead.csd */
    (void)channel;
    (void)pitch;
}

void engine_csound_render(float *left, float *right, int nframes) {
    if (!g_csound) {
        memset(left,  0, sizeof(float) * (size_t)nframes);
        memset(right, 0, sizeof(float) * (size_t)nframes);
        return;
    }

    /* Process in g_ksmps-sized blocks.
     * Because BLOCK_SIZE (512) is an exact multiple of ksmps (64),
     * there is no fractional remainder to handle. */
    int out_idx = 0;

    while (out_idx < nframes) {
        csoundPerformKsmps(g_csound);

        MYFLT *spout = csoundGetSpout(g_csound);
        int    avail = nframes - out_idx;
        int    copy  = (avail < g_ksmps) ? avail : g_ksmps;

        for (int i = 0; i < copy; i++) {
            /* Csound 0dBFS = 1.0 when compiled with --use-double */
            left [out_idx + i] = (float)spout[i * g_nchnls];
            right[out_idx + i] = (float)spout[i * g_nchnls +
                                               (g_nchnls > 1 ? 1 : 0)];
        }
        out_idx += copy;
    }
}
