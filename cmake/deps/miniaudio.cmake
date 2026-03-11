# cmake/deps/miniaudio.cmake
# ----------------------------------------------------------------
#  miniaudio — single-header audio I/O library
#
#  Fetched directly from GitHub; no submodule required.
#  We expose it as an INTERFACE target so consumers only need
#  to link miniaudio_headers to get the include path.
# ----------------------------------------------------------------

include(FetchContent)

FetchContent_Declare(
    miniaudio
    GIT_REPOSITORY https://github.com/mackron/miniaudio.git
    GIT_TAG        master
    GIT_SHALLOW    TRUE
)

# miniaudio has no CMakeLists.txt — we just need the header directory
FetchContent_GetProperties(miniaudio)
if(NOT miniaudio_POPULATED)
    FetchContent_Populate(miniaudio)
endif()

add_library(miniaudio_headers INTERFACE)
target_include_directories(miniaudio_headers INTERFACE
    ${miniaudio_SOURCE_DIR}
)
