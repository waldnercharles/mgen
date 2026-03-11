# ==============================================================
#  Makefile — convenience wrapper around CMake
#
#  make configure   configure with CMake (fetches miniaudio + libpd)
#  make             build (configure first if needed)
#  make run         build then run
#  make test        run for 5 seconds, then exit
#  make soundfont   download MuseScore General SF2
#  make check       verify all deps and assets are present
#  make clean       remove the build directory
#  make deps        install FluidSynth + Csound via package manager
# ==============================================================

UNAME_S   := $(shell uname -s)
BUILD_DIR := build
BINARY    := $(BUILD_DIR)/genmusic
NPROC     := $(shell nproc 2>/dev/null || sysctl -n hw.logicalcpu 2>/dev/null || echo 4)

SOUNDFONT_URL := https://ftp.osuosl.org/pub/musescore/soundfont/MuseScore_General/MuseScore_General.sf2
SOUNDFONT_DST := assets/default.sf2

ifeq ($(UNAME_S),Darwin)
  TIMEOUT := gtimeout
else
  TIMEOUT := timeout
endif

.PHONY: all configure build run test soundfont check clean deps

all: build

configure: $(BUILD_DIR)/CMakeCache.txt

$(BUILD_DIR)/CMakeCache.txt:
	cmake -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=RelWithDebInfo

build: $(BUILD_DIR)/CMakeCache.txt
	cmake --build $(BUILD_DIR) -j$(NPROC)

run: build soundfont
	./$(BINARY)

test: build
	@echo "Running 5-second audio test..."
	$(TIMEOUT) 5 ./$(BINARY) || true
	@echo "Test complete."

soundfont:
	@mkdir -p assets
	@if [ -f "$(SOUNDFONT_DST)" ]; then \
	  echo "SoundFont already present — $(SOUNDFONT_DST)"; \
	else \
	  echo "Downloading SoundFont (~200 MB)..."; \
	  curl -L --progress-bar "$(SOUNDFONT_URL)" -o "$(SOUNDFONT_DST)" \
	    && echo "Saved to $(SOUNDFONT_DST)" \
	    || echo "Download failed. Place any .sf2 at $(SOUNDFONT_DST)"; \
	fi

clean:
	rm -rf $(BUILD_DIR)
