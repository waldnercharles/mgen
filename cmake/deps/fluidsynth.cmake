# cmake/deps/fluidsynth.cmake
# ----------------------------------------------------------------
#  FluidSynth — SF2 sample-based synthesizer (built from source)
#
#  Fetched from GitHub and built via ExternalProject with minimal
#  features enabled. Requires glib-2.0 on the system.
#
#  Result: an IMPORTED target `FluidSynth::FluidSynth`.
# ----------------------------------------------------------------

include(FetchContent)
include(ExternalProject)

FetchContent_Declare(
    fluidsynth_src
    GIT_REPOSITORY https://github.com/FluidSynth/fluidsynth.git
    GIT_TAG        v2.4.0
    GIT_SHALLOW    TRUE
)

FetchContent_GetProperties(fluidsynth_src)
if(NOT fluidsynth_src_POPULATED)
    FetchContent_Populate(fluidsynth_src)
endif()

set(FLUIDSYNTH_INSTALL_DIR ${CMAKE_BINARY_DIR}/fluidsynth-install)

if(APPLE)
    set(_FS_LIB ${FLUIDSYNTH_INSTALL_DIR}/lib/libfluidsynth.a)
else()
    set(_FS_LIB ${FLUIDSYNTH_INSTALL_DIR}/lib/libfluidsynth.a)
endif()

include(ProcessorCount)
ProcessorCount(NCPUS)
if(NCPUS EQUAL 0)
    set(NCPUS 4)
endif()

ExternalProject_Add(fluidsynth_build
    SOURCE_DIR     ${fluidsynth_src_SOURCE_DIR}
    BINARY_DIR     ${CMAKE_BINARY_DIR}/fluidsynth-build
    CMAKE_ARGS
        -DCMAKE_INSTALL_PREFIX=${FLUIDSYNTH_INSTALL_DIR}
        -DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}
        -DBUILD_SHARED_LIBS=OFF
        -Denable-aufile=OFF
        -Denable-dbus=OFF
        -Denable-ipv6=OFF
        -Denable-jack=OFF
        -Denable-ladspa=OFF
        -Denable-libinstpatch=OFF
        -Denable-libsndfile=OFF
        -Denable-midishare=OFF
        -Denable-opensles=OFF
        -Denable-oboe=OFF
        -Denable-network=OFF
        -Denable-oss=OFF
        -Denable-dsound=OFF
        -Denable-waveout=OFF
        -Denable-winmidi=OFF
        -Denable-sdl2=OFF
        -Denable-pulseaudio=OFF
        -Denable-pipewire=OFF
        -Denable-readline=OFF
        -Denable-coreaudio=OFF
        -Denable-coremidi=OFF
        -Denable-framework=OFF
    BUILD_BYPRODUCTS ${_FS_LIB}
    BUILD_COMMAND ${CMAKE_COMMAND} --build . -j${NCPUS}
    INSTALL_COMMAND ${CMAKE_COMMAND} --install .
)

add_library(FluidSynth::FluidSynth STATIC IMPORTED GLOBAL)
add_dependencies(FluidSynth::FluidSynth fluidsynth_build)
set_target_properties(FluidSynth::FluidSynth PROPERTIES
    IMPORTED_LOCATION ${_FS_LIB}
)

# FluidSynth links against glib-2.0 and gthread-2.0
find_package(PkgConfig REQUIRED)
pkg_check_modules(GLIB2 REQUIRED IMPORTED_TARGET glib-2.0 gthread-2.0)

# Create include dir at configure time so CMake doesn't complain
file(MAKE_DIRECTORY ${FLUIDSYNTH_INSTALL_DIR}/include)
target_include_directories(FluidSynth::FluidSynth INTERFACE
    ${FLUIDSYNTH_INSTALL_DIR}/include
)
target_link_libraries(FluidSynth::FluidSynth INTERFACE
    PkgConfig::GLIB2
)
