# cmake/deps/csound.cmake
# ----------------------------------------------------------------
#  Csound — FM synthesis / DSP engine (built from source)
#
#  Fetched from GitHub and built via ExternalProject with minimal
#  features enabled. Requires libsndfile on the system.
#
#  Result: an IMPORTED target `Csound::Csound`.
# ----------------------------------------------------------------

include(FetchContent)
include(ExternalProject)

FetchContent_Declare(
    csound_src
    GIT_REPOSITORY https://github.com/csound/csound.git
    GIT_TAG        csound6
    GIT_SHALLOW    TRUE
)

FetchContent_GetProperties(csound_src)
if(NOT csound_src_POPULATED)
    FetchContent_Populate(csound_src)
endif()

set(CSOUND_INSTALL_DIR ${CMAKE_BINARY_DIR}/csound-install)
set(_CS_LIB ${CSOUND_INSTALL_DIR}/lib/libCsoundLib64.a)
set(_CS_FRAMEWORK_DIR ${CMAKE_BINARY_DIR}/csound-framework)
set(_CS_INC_DIR ${CMAKE_BINARY_DIR}/csound-include/csound)

include(ProcessorCount)
ProcessorCount(NCPUS)
if(NCPUS EQUAL 0)
    set(NCPUS 4)
endif()

# Source includes <csound/csound.h>, so we need headers under a csound/ subdirectory.
# On macOS, Csound installs headers into a framework bundle, so we copy them
# into a conventional layout as a post-install step.
if(APPLE)
    set(_CS_HEADER_SRC ${_CS_FRAMEWORK_DIR}/CsoundLib64.framework/Versions/6.0/Headers)
else()
    set(_CS_HEADER_SRC ${CSOUND_INSTALL_DIR}/include/csound)
endif()

ExternalProject_Add(csound_build
    SOURCE_DIR     ${csound_src_SOURCE_DIR}
    BINARY_DIR     ${CMAKE_BINARY_DIR}/csound-build
    CMAKE_ARGS
        -DCMAKE_INSTALL_PREFIX=${CSOUND_INSTALL_DIR}
        -DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}
        -DBUILD_UTILITIES=OFF
        -DBUILD_TESTS=OFF
        -DBUILD_CSOUND_AC=OFF
        -DBUILD_CSBEATS=OFF
        -DBUILD_MULTI_CORE=OFF
        -DBUILD_RELEASE=ON
        -DUSE_ALSA=OFF
        -DUSE_JACK=OFF
        -DUSE_PORTAUDIO=OFF
        -DUSE_PORTMIDI=OFF
        -DUSE_PULSEAUDIO=OFF
        -DUSE_COREMIDI=OFF
        -DUSE_CURL=OFF
        -DUSE_FLTK=OFF
        -DBUILD_STATIC_LIBRARY=ON
        -DCS_FRAMEWORK_DEST=${_CS_FRAMEWORK_DIR}
    BUILD_BYPRODUCTS ${_CS_LIB}
    BUILD_COMMAND ${CMAKE_COMMAND} --build . -j${NCPUS}
    INSTALL_COMMAND
        ${CMAKE_COMMAND} --install .
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${_CS_HEADER_SRC} ${_CS_INC_DIR}
)

# Create the include dir at configure time so CMake validation passes
file(MAKE_DIRECTORY ${_CS_INC_DIR})

add_library(Csound::Csound STATIC IMPORTED GLOBAL)
add_dependencies(Csound::Csound csound_build)
set_target_properties(Csound::Csound PROPERTIES
    IMPORTED_LOCATION ${_CS_LIB}
)
# Point at parent of csound/ so #include <csound/csound.h> resolves
target_include_directories(Csound::Csound INTERFACE
    ${CMAKE_BINARY_DIR}/csound-include
)

# Csound requires libsndfile
find_package(PkgConfig REQUIRED)
pkg_check_modules(SNDFILE REQUIRED IMPORTED_TARGET sndfile)
target_link_libraries(Csound::Csound INTERFACE
    PkgConfig::SNDFILE
)
if(APPLE)
    target_link_libraries(Csound::Csound INTERFACE
        "-framework Accelerate"
    )
endif()
