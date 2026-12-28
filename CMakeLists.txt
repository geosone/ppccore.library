# SPDX-License-Identifier: LGPL-2.1-only
# Copyright (C) 2026 SpeedUP PPC 1200 project
#
# ppccore.library, the PowerPC kernel of the SpeedUP PPC cards, built on Linux with vbcc, vasm and vlink.
#
#   cmake -S . -B build -DWARPOS_INCLUDE=<include directory of the WarpOS developer files>
#   cmake --build build
#
# Cache variables:
#   WARPOS_INCLUDE  include directory of the WarpOS developer material (WarpUP 5.1: fd/powerpc_lib.fd,
#                   clib/powerpc_protos.h, powerpc/). Not part of this repository. Required.
#   NDK_INCLUDE     AmigaOS NDK include directory (default: the one of /opt/amiga)
#   PPCCORE_OUT     where ppccore.library goes (default <build directory>/out)
#   PPCCORE_DEBUG   ON: progress messages on the serial port
#
# Needs in PATH: vc, vbccm68k, vbccppc, vasmm68k_mot, vasmppc_std, vlink; python3.
# Can be used with add_subdirectory().
cmake_minimum_required(VERSION 3.16)
project(ppccore.library NONE)

set(WARPOS_INCLUDE "" CACHE PATH "Include directory of the WarpOS developer files")
set(NDK_INCLUDE "/opt/amiga/m68k-amigaos/ndk-include" CACHE PATH "AmigaOS NDK include directory")
set(PPCCORE_OUT "${CMAKE_CURRENT_BINARY_DIR}/out" CACHE PATH "Directory for ppccore.library")
option(PPCCORE_DEBUG "Progress messages on the serial port" OFF)

if(NOT EXISTS "${WARPOS_INCLUDE}/fd/powerpc_lib.fd")
    message(FATAL_ERROR "WarpOS developer files not found - set WARPOS_INCLUDE (needs fd/powerpc_lib.fd)")
endif()
foreach(tool vc vasmm68k_mot vasmppc_std vlink python3)
    find_program(PPCCORE_T_${tool} ${tool})
    if(NOT PPCCORE_T_${tool})
        message(FATAL_ERROR "${tool} not found in PATH")
    endif()
endforeach()

set(R "${CMAKE_CURRENT_SOURCE_DIR}")
set(S "${R}/kernel")
set(B "${CMAKE_CURRENT_BINARY_DIR}")
set(O "${B}/o")
set(GEN "${B}/inc")
set(VBCC_DIR "${R}/buildsupport/vbcc")
set(ENV_VBCC ${CMAKE_COMMAND} -E env "VBCC=${VBCC_DIR}")
set(INC "-I${GEN}" "-I${VBCC_DIR}/include" "-I${NDK_INCLUDE}" "-I${WARPOS_INCLUDE}")
set(DEF -DSUP1200)
if(PPCCORE_DEBUG)
    list(APPEND DEF -DDEBUG)
endif()
file(GLOB HEADERS "${S}/*.h" "${S}/*.i")

# inline call headers that the vbcc target archive used to provide, made from the developer files
add_custom_command(
    OUTPUT "${GEN}/inline/powerpc_protos.h" "${GEN}/proto/powerpc.h"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${GEN}/inline" "${GEN}/proto" "${O}"
    COMMAND "${PPCCORE_T_python3}" -I "${R}/buildsupport/gen_vbcc_inline.py" "${WARPOS_INCLUDE}/fd/powerpc_lib.fd"
            "${WARPOS_INCLUDE}/clib/powerpc_protos.h" PowerPCBase "${GEN}/inline/powerpc_protos.h"
    COMMAND ${CMAKE_COMMAND} -E copy "${R}/buildsupport/proto_powerpc.h" "${GEN}/proto/powerpc.h"
    DEPENDS "${R}/buildsupport/gen_vbcc_inline.py" "${R}/buildsupport/proto_powerpc.h"
    VERBATIM)
set(GENERATED "${GEN}/inline/powerpc_protos.h" "${GEN}/proto/powerpc.h")

set(OBJECTS)
function(ppccore_object name source)
    add_custom_command(OUTPUT "${O}/${name}.o" COMMAND ${ARGN} -o "${O}/${name}.o" "${source}"
        WORKING_DIRECTORY "${S}" DEPENDS "${S}/${source}" ${HEADERS} ${GENERATED} VERBATIM)
endfunction()
foreach(f setupppc kernel supportppc)
    ppccore_object(${f}asm ${f}.s "${PPCCORE_T_vasmppc_std}" -quiet -many -mppc32 -mavec -Fhunk -DSUP1200=1)
    ppccore_object(${f} ${f}.c ${ENV_VBCC} "${PPCCORE_T_vc}" +warpos ${DEF} -c99 ${INC} -O2 -speed -c)
endforeach()
ppccore_object(functions68kasm functions68k.s "${PPCCORE_T_vasmm68k_mot}" -quiet "-I${NDK_INCLUDE}" "-I${WARPOS_INCLUDE}"
              -m68020up -Fhunk)
# vbcc 0.9g stops with an internal error on this file at -O2
ppccore_object(functionsppc functionsppc.c ${ENV_VBCC} "${PPCCORE_T_vc}" +warpos ${DEF} -c99 ${INC} -O1 -c)
foreach(f support68k functions68k libinit)
    ppccore_object(${f} ${f}.c ${ENV_VBCC} "${PPCCORE_T_vc}" ${DEF} -cpu=68030 -sc -cpp-comments -c99 ${INC} -nostdlib
                  -O2 -speed -c)
endforeach()

# The order is fixed: the start code walks the segment list 68k code -> PowerPC set-up -> kernel -> functions.
set(ORDER libinit functions68kasm functions68k support68k setupppcasm setupppc kernelasm kernel functionsppc
          supportppcasm supportppc)
set(OBJECT_FILES)
set(OBJECT_NAMES)
foreach(o ${ORDER})
    list(APPEND OBJECT_FILES "${O}/${o}.o")
    list(APPEND OBJECT_NAMES "${o}.o")
endforeach()
add_custom_command(
    OUTPUT "${PPCCORE_OUT}/ppccore.library"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${PPCCORE_OUT}"
    COMMAND ${ENV_VBCC} "${PPCCORE_T_vc}" -cpu=68030 -sc -nostdlib -o "${PPCCORE_OUT}/ppccore.library" ${OBJECT_NAMES}
    WORKING_DIRECTORY "${O}"
    DEPENDS ${OBJECT_FILES}
    COMMENT "ppccore.library"
    VERBATIM)
add_custom_target(ppccore ALL DEPENDS "${PPCCORE_OUT}/ppccore.library")
