# Generative Music System

A continuously generative music engine in C, combining four synthesis/audio libraries into a single unified pipeline.

```
┌─────────────────────────────────────────────────────────┐
│              Composition Layer  (composition.c)         │
│   I–V–vi–IV progression · Markov melody · drum grid     │
└────────┬──────────────┬──────────────┬──────────────────┘
         │              │              │
         ▼              ▼              ▼
  ┌────────────┐ ┌──────────────┐ ┌──────────┐
  │ FluidSynth │ │    Csound    │ │  libpd   │
  │  drums +   │ │  FM lead     │ │  detuned │
  │  bass +    │ │  synthesizer │ │  pad     │
  │  chords    │ │  (lead.csd)  │ │(texture  │
  │  (SF2 kit) │ │              │ │  .pd)    │
  └─────┬──────┘ └──────┬───────┘ └────┬─────┘
        │               │              │
        └───────────────┴──────────────┘
                        │
               ┌────────▼────────┐
               │   miniaudio     │   ← hardware output
               │  (audio I/O +   │
               │    mixer)       │
               └─────────────────┘
```

## What each engine does

| Engine         | Role                                                                         | How it's provided                       |
| -------------- | ---------------------------------------------------------------------------- | --------------------------------------- |
| **miniaudio**  | Audio I/O backbone. Owns the callback, runs the sequencer, mixes all buffers | FetchContent (auto)                     |
| **FluidSynth** | Sampled instruments: Rhodes chords, fingered bass, GM drum kit               | System package                          |
| **Csound**     | FM lead synthesizer — bright metallic attack, smooth sustain                 | System package                          |
| **libpd**      | Detuned two-oscillator pad texture (Pure Data embedded)                      | FetchContent + built from source (auto) |

## Quick start

```bash
# 1. Install system libraries
#    macOS:  brew install fluidsynth csound
#    Ubuntu: sudo apt install libfluidsynth-dev libcsound64-dev
make deps

# 2. Download the SoundFont (~200 MB, one time)
make soundfont

# 3. Configure — fetches miniaudio and libpd automatically
make configure

# 4. Verify everything is in place
make check

# 5. Build and run
make run
```

## Make targets

| Target                | Description                                                            |
| --------------------- | ---------------------------------------------------------------------- |
| `make configure`      | Run CMake — fetches miniaudio (FetchContent) and clones + builds libpd |
| `make` / `make build` | Compile the project (auto-configures if needed)                        |
| `make run`            | Build then run                                                         |
| `make test`           | Run for 5 seconds then exit                                            |
| `make soundfont`      | Download MuseScore General SF2 to `assets/default.sf2`                 |
| `make check`          | Verify all dependencies and assets are present                         |
| `make deps`           | Install FluidSynth + Csound via Homebrew or apt                        |
| `make clean`          | Remove the `build/` directory                                          |

## Composition

The generative layer (`src/composition.c`) drives all three synthesis engines from a common tick-based sequencer at 120 BPM, 48 ticks/beat:

- **Harmony:** I–V–vi–IV in C major (4-bar loop)
- **Bass:** root on beat 1, fifth on beat 3, occasional passing tones (FluidSynth ch 1)
- **Chords:** staccato stabs on downbeat + occasional syncopated hits (FluidSynth ch 0)
- **Drums:** four-on-the-floor kick, snare on 2 & 4, eighth-note hi-hats (FluidSynth ch 9)
- **Melody:** scale-degree Markov chain, biased toward chord tones (Csound FM)
- **Pad:** long sustains following chord root every 2 bars (libpd)

## Extending it

**Change the chord progression** — edit `CHORD_ROOT[]` and `CHORD_TYPE[]` in `src/composition.c`.

**Change BPM** — edit `sequencer_init(&g_sequencer, 120.0)` in `src/engine_miniaudio.c`.

**Change the FM timbre** — edit `assets/lead.csd`. Try different `iModRatio` values: 1.5 = hollow, 3.0 = bell-like.

**Change the drum pattern** — edit the `*_STEPS[]` arrays in `src/composition.c`.

**Modify the pad** — edit `assets/texture.pd` directly or open it in Pure Data.

## Project structure

```
genmusic/
├── Makefile                    convenience wrapper (configure/build/run/check/soundfont)
├── CMakeLists.txt              root build definition
├── cmake/
│   └── deps/
│       ├── miniaudio.cmake     FetchContent → INTERFACE header target
│       ├── libpd.cmake         FetchContent + ExternalProject → IMPORTED static lib
│       ├── fluidsynth.cmake    find_package / pkg-config fallback
│       └── csound.cmake        find_package / pkg-config fallback (csound64 or csound)
├── src/
│   ├── main.c                  entry point, engine init/shutdown
│   ├── engine.h                shared constants (SAMPLE_RATE, BLOCK_SIZE)
│   ├── sequencer.h / .c        tick-based sequencer
│   ├── composition.h / .c      generative music logic (the interesting part)
│   ├── engine_miniaudio.h / .c audio I/O + mixer
│   ├── engine_fluid.h / .c     FluidSynth wrapper
│   ├── engine_csound.h / .c    Csound wrapper
│   └── engine_pd.h / .c        libpd wrapper
└── assets/
    ├── lead.csd                Csound FM instrument
    ├── texture.pd              Pure Data pad patch
    └── default.sf2             SoundFont (downloaded via `make soundfont`)
```
