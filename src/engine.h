#pragma once

/* ---------------------------------------------------------------
 *  engine.h  —  Shared constants and engine interface
 * --------------------------------------------------------------- */

#include <stdint.h>

#define SAMPLE_RATE     44100
#define AUDIO_CHANNELS  2
#define BLOCK_SIZE      512   /* frames per audio callback; must be
                                 a multiple of ksmps (64) and libpd
                                 blocksize (64): 512 / 64 = 8 exactly */
