/* SPDX-License-Identifier: LGPL-2.1-only
 * Copyright (C) 2026 SpeedUP PPC 1200 project
 *
 * ppccore.library - the shared PowerPC kernel of the SpeedUP PPC cards: the interface its front ends
 * (powerpc.library for WarpOS programs, ppc.library for PowerUP programs) use. Not for applications.
 * 68k side, register arguments, library base in a6.
 */
#ifndef PPCCORE_PPCCORE_H
#define PPCCORE_PPCCORE_H

#define PPCCORE_NAME      "ppccore.library"
#define PPCCORE_INTERFACE 2             /* interface version, counted up with every change */

/* -30  ULONG CoreInterface(void)                 interface version of the library that answers
 * -36  ULONG CoreInfo(ULONG item)(d0)            one value about the processor and the kernel, 0 if unknown
 * -42  struct Library *CoreAttach(ULONG frontEnd, BPTR segments)(d0,a0)
 *                                               a front end that brings a library base of the kernel's into the
 *                                               library list announces itself; returns that base. The kernel takes
 *                                               it out again when the system expunges it and returns the segments. */
#define PPCCORE_LVO_INTERFACE (-30)
#define PPCCORE_LVO_INFO      (-36)
#define PPCCORE_LVO_ATTACH    (-42)

#define PPCCORE_FRONTEND_WARPOS 1       /* powerpc.library */

#define PPCCORE_INFO_PVR       1        /* processor version register */
#define PPCCORE_INFO_CPU_HZ    2        /* core clock in Hz */
#define PPCCORE_INFO_BUS_HZ    3        /* bus clock in Hz */
#define PPCCORE_INFO_CPUS      4        /* number of PowerPC processors */
#define PPCCORE_INFO_HID1      5        /* HID1 as the kernel found it (PLL setting in the top bits) */
#define PPCCORE_INFO_RUNNING   6        /* 1 = the kernel has reported ready */
/* the kernel is started on the stack of whoever opens the library first (the system's library loader):
 * size of that stack, bytes free when the start began, bytes of it the start never touched (the reserve) */
#define PPCCORE_INFO_START_STACK       7
#define PPCCORE_INFO_START_FREE_ENTRY  8
#define PPCCORE_INFO_START_RESERVE     9
/* interface 2: base of the kernel's function table, for a front end that does not put it into the library
 * list. 68k functions at the offsets of the WarpOS powerpc.library (RunPPC -30, AllocVec32 -54, FreeVec32 -60,
 * SetCache68K -96 ...), PowerPC functions at its PowerPC offsets (Run68K -298, AllocVecPPC -322 ...). That
 * table is the kernel's only function set so far; a front-end-neutral one is not defined yet. */
#define PPCCORE_INFO_KERNEL_BASE       10

#endif
