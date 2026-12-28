# ppccore.library for AmigaOS 3.x, built with m68k-amigaos-gcc.
#
#   cmake -S . -B build && cmake --build build
#
# Cache variables:
#   M68K_BIN         directory with m68k-amigaos-gcc (default /opt/amiga/bin)
#   PPCCORE_OUT   where the library goes (default <build directory>/out)

#
# The compiler is called directly (no C library, no start-up code); no CMake toolchain file is needed.
# Can be used with add_subdirectory().
cmake_minimum_required(VERSION 3.16)
project(ppccore.library NONE)

set(M68K_BIN "/opt/amiga/bin" CACHE PATH "Directory with the m68k-amigaos GCC")
set(PPCCORE_OUT "${CMAKE_CURRENT_BINARY_DIR}/out" CACHE PATH "Directory for ppccore.library")

find_program(PPCCORE_CC m68k-amigaos-gcc HINTS "${M68K_BIN}")
if(NOT PPCCORE_CC)
    message(FATAL_ERROR "m68k-amigaos-gcc is needed (set M68K_BIN)")
endif()
set(S "${CMAKE_CURRENT_SOURCE_DIR}")
add_custom_command(
    OUTPUT "${PPCCORE_OUT}/ppccore.library"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${PPCCORE_OUT}"
    COMMAND ${CMAKE_COMMAND} -E env "PATH=${M68K_BIN}:$ENV{PATH}" "${PPCCORE_CC}" -m68020-60 -O1 -Wall -Wno-pointer-sign
            -fno-toplevel-reorder -nostartfiles -nostdlib  -o "${PPCCORE_OUT}/ppccore.library" "${S}/src/ppccore.c" -lgcc
    DEPENDS "${S}/src/ppccore.c" "${S}/include/ppccore/ppccore.h"
    COMMENT "ppccore.library"
    VERBATIM)
add_custom_target(ppccore ALL DEPENDS "${PPCCORE_OUT}/ppccore.library")
