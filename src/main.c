#include <stdio.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>

#include "engine_miniaudio.h"
#include "engine_fluid.h"
#include "engine_csound.h"
#include "engine_pd.h"
#include "composition.h"

/* ------------------------------------------------------------------ */

static volatile int g_running = 1;

static void on_signal(int sig) {
    (void)sig;
    g_running = 0;
}

/* ------------------------------------------------------------------ */

int main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    signal(SIGINT,  on_signal);
    signal(SIGTERM, on_signal);

    printf("\n");
    printf("  ╔══════════════════════════════════════════╗\n");
    printf("  ║       Generative Music System            ║\n");
    printf("  ║  FluidSynth + Csound + libpd + miniaudio ║\n");
    printf("  ╚══════════════════════════════════════════╝\n");
    printf("\n");

    /* ---- FluidSynth ----------------------------------------- */
    const char *sf_path = "assets/default.sf2";
    printf("[init] FluidSynth  (%s)\n", sf_path);
    if (engine_fluid_init(sf_path) != 0) {
        fprintf(stderr, "ERROR: FluidSynth init failed.\n"
                        "       Is assets/default.sf2 present?  (make soundfont)\n");
        return 1;
    }

    /* ---- Csound ---------------------------------------------- */
    const char *csd_path = "assets/lead.csd";
    printf("[init] Csound      (%s)\n", csd_path);
    if (engine_csound_init(csd_path) != 0) {
        fprintf(stderr, "ERROR: Csound init failed.\n"
                        "       Is assets/lead.csd present?\n");
        engine_fluid_shutdown();
        return 1;
    }

    /* ---- libpd ----------------------------------------------- */
    const char *pd_dir  = "assets";
    const char *pd_file = "texture.pd";
    printf("[init] libpd       (%s/%s)\n", pd_dir, pd_file);
    if (engine_pd_init(pd_dir, pd_file) != 0) {
        fprintf(stderr, "ERROR: libpd init failed.\n"
                        "       Is assets/texture.pd present?\n");
        engine_csound_shutdown();
        engine_fluid_shutdown();
        return 1;
    }

    /* ---- Composition ----------------------------------------- */
    composition_init();

    /* ---- Audio device (starts the callback loop) ------------- */
    printf("[init] miniaudio   (starting device)\n");
    if (miniaudio_engine_init() != 0) {
        fprintf(stderr, "ERROR: audio device init failed.\n");
        engine_pd_shutdown();
        engine_csound_shutdown();
        engine_fluid_shutdown();
        return 1;
    }

    printf("\n  Generating music...  Ctrl+C to stop.\n\n");

    while (g_running) {
        miniaudio_engine_sleep_ms(100);
    }

    /* ---- Shutdown (reverse order) ---------------------------- */
    printf("\n[shutdown] stopping...\n");
    miniaudio_engine_shutdown();
    engine_pd_shutdown();
    engine_csound_shutdown();
    engine_fluid_shutdown();

    printf("[shutdown] done.\n");
    return 0;
}
