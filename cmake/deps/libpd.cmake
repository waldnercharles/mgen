# cmake/deps/libpd.cmake
# ----------------------------------------------------------------
#  libpd — Pure Data embedded
#
#  libpd's own build system is a Makefile, not CMake.
#  We use FetchContent to clone it and ExternalProject_Add to
#  invoke its Makefile, then link the resulting static library.
#
#  Result: an IMPORTED static library target `libpd_static`
#          that carries the correct include paths.
# ----------------------------------------------------------------

include(FetchContent)
include(ExternalProject)

FetchContent_Declare(
    libpd_src
    GIT_REPOSITORY https://github.com/libpd/libpd.git
    GIT_TAG        master
    GIT_SHALLOW    TRUE
    GIT_SUBMODULES ""
)

FetchContent_GetProperties(libpd_src)
if(NOT libpd_src_POPULATED)
    FetchContent_Populate(libpd_src)
    execute_process(
        COMMAND git submodule update --init --recursive
        WORKING_DIRECTORY ${libpd_src_SOURCE_DIR}
        RESULT_VARIABLE _pd_sub_result
    )
    if(NOT _pd_sub_result EQUAL 0)
        message(WARNING "libpd submodule init returned ${_pd_sub_result}. "
                        "Build may fail if pure-data sources are missing.")
    endif()
endif()

set(_LIBPD_LIB_NAME "libpd.a")

set(LIBPD_INSTALL_DIR  ${CMAKE_BINARY_DIR}/libpd-install)
set(LIBPD_STATIC_LIB   ${LIBPD_INSTALL_DIR}/libs/${_LIBPD_LIB_NAME})
set(LIBPD_INCLUDE_DIR  ${libpd_src_SOURCE_DIR}/libpd_wrapper)

include(ProcessorCount)
ProcessorCount(NCPUS)
if(NCPUS EQUAL 0)
    set(NCPUS 4)
endif()

ExternalProject_Add(libpd_build
    SOURCE_DIR        ${libpd_src_SOURCE_DIR}
    BINARY_DIR        ${CMAKE_BINARY_DIR}/libpd-build
    CONFIGURE_COMMAND ""
    BUILD_COMMAND
        ${CMAKE_MAKE_PROGRAM}
            -C ${libpd_src_SOURCE_DIR}
            STATIC=true
            MULTI_INSTANCE=true
            -j${NCPUS}
    INSTALL_COMMAND
        ${CMAKE_COMMAND} -E make_directory ${LIBPD_INSTALL_DIR}/libs
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${libpd_src_SOURCE_DIR}/libs/${_LIBPD_LIB_NAME}
            ${LIBPD_INSTALL_DIR}/libs/${_LIBPD_LIB_NAME}
    BUILD_BYPRODUCTS ${LIBPD_STATIC_LIB}
)

add_library(libpd_static STATIC IMPORTED GLOBAL)
add_dependencies(libpd_static libpd_build)
set_target_properties(libpd_static PROPERTIES
    IMPORTED_LOCATION ${LIBPD_STATIC_LIB}
)
target_include_directories(libpd_static INTERFACE
    ${LIBPD_INCLUDE_DIR}
    ${libpd_src_SOURCE_DIR}/pure-data/src
)
