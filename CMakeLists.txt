cmake_minimum_required(VERSION 3.21)
project(genmusic C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# ================================================================
#  Build type default
# ================================================================
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()

# ================================================================
#  Output binary to build root for convenience
# ================================================================
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

# ================================================================
#  Dependencies
# ================================================================
include(cmake/deps/miniaudio.cmake)
include(cmake/deps/libpd.cmake)
include(cmake/deps/fluidsynth.cmake)
include(cmake/deps/csound.cmake)

# ================================================================
#  Main executable
# ================================================================
add_executable(genmusic
    src/main.c
    src/sequencer.c
    src/composition.c
    src/engine_miniaudio.c
    src/engine_fluid.c
    src/engine_csound.c
    src/engine_pd.c
)

target_compile_options(genmusic PRIVATE -Wall -Wextra)

target_include_directories(genmusic PRIVATE
    src
)

target_link_libraries(genmusic PRIVATE
    miniaudio_headers
    libpd_static
    FluidSynth::FluidSynth
    Csound::Csound
)

# Platform-specific link requirements for miniaudio
if(APPLE)
    target_link_libraries(genmusic PRIVATE
        "-framework CoreAudio"
        "-framework AudioUnit"
        "-framework AudioToolbox"
        "-framework CoreFoundation"
    )
elseif(UNIX)
    target_link_libraries(genmusic PRIVATE asound pthread)
endif()

target_link_libraries(genmusic PRIVATE m dl)

