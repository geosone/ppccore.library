# ppccore.library

The shared PowerPC kernel of the SpeedUP PPC 1200 accelerator project for classic AmigaOS 3.x.

One kernel owns the PowerPC: card set-up, tasks, memory, interrupts and the message path to the
68k. Two libraries of equal rank are front ends of it and do not call each other:

- `powerpc.library` - the WarpOS interface (https://github.com/geosone/powerpc.library)
- `ppc.library` - the PowerUp interface (https://github.com/geosone/ppc.library)

so WarpOS and PowerUp programs can run at the same time. Only this module touches the hardware;
support for another card is added here and nowhere else.

## State (2026-12-28): the kernel lives here

Tried in an emulator only (FS-UAE with a model of the card); nothing has run on hardware.

- `kernel/` holds the kernel: the sources of the project's `powerpc.library` fork (PowerPCAmiga, MIT, notices
  kept), moved here as they were. This library starts the PowerPC, owns its tasks, memory, interrupts and
  the message path to the 68k, and is never removed while the PowerPC runs.
- Functions for the front ends (`include/ppccore/ppccore.h`): `CoreInterface` (-30), `CoreInfo` (-36:
  processor version, core and bus clock, processor count, HID1, kernel running), `CoreAttach` (-42).
- `powerpc.library` is now a small front end: it opens this library and calls `CoreAttach`, which enters the
  WarpOS library base (kept ready by the kernel) into the library list, with the stand-in `warp.library` and
  the WarpOS loader patches (LoadSeg, NewLoadSeg). When the system expunges that base, the kernel takes all
  three back - if nobody else has patched over them - and the front end's file is freed. The base itself,
  the kernel and the PowerPC tasks stay; a later open brings the same base back.
- `ppc.library` opens this library directly and has a real expunge.
- Shown in the emulator: both front ends in one session in either order; after a memory flush both are
  gone and the kernel stays; either one alone is loaded again and works; with one in use the other is
  flushed and loaded again.

**Not yet as it should be:**
- The WarpOS function set (the PowerPC and 68k functions behind the WarpOS base) still lives in the kernel
  file and is the kernel's internal interface; the loader patches too. `powerpc.library` only registers.
  Moving WarpOS-only parts out is later work and needs a per-task owner mark first.
- `ppc.library` starts PowerPC code through the kernel's table (`CoreInfo` item 10, interface 2: the table
  at the WarpOS offsets - there is no front-end-neutral function set yet). Its programs run as kernel tasks
  started by the kernel's `RunPPC`; PowerUP tasks of their own kind do not exist yet.
- The lowest memory page can be read by PowerPC programs (PowerUP start code reads address 4) and not
  written. On the card this means the PowerPC must be able to read Amiga low memory - not checked on hardware.
- A PowerPC program that takes an exception: the kernel opens its "PowerPC Exception" window with the
  register dump and writes one line to the serial port; the 68k side of that program goes on waiting (as
  in the kernel this one came from). Other programs go on.
- Pages get their page table entry on first access. Such a fault can arrive anywhere, also with the stack
  pointer in a page never touched or while an exception handler runs (the original WarpOS runs handlers
  with the MMU off). The exception entry therefore saves the interrupted state before translation is
  switched on again and serves "no entry" faults at once on a stack of its own (`kernel.s`). With that the
  debugger `wosdb` (Aminet) works: stop at the first instruction, single step, register and memory display,
  run. Other exceptions taken while a handler runs still overwrite the task's saved state (as in the
  kernel this one came from).
- Kernel start on the loader's stack: measured reserve (bytes never touched) 2984 of 4096 under Kickstart
  3.2 and 908 of 2048 under 3.1 (`CoreInfo` item 9). The stack cannot be changed earlier, because the start
  routine holds pointers into it.
- `CoreInfo` reads two words in the kernel's page that share a cache line with a counter the PowerPC keeps
  writing; whether the 68k sees them on the real card (no bus snooping) is not shown.

## Build

    cmake -S . -B build -DWARPOS_INCLUDE=<include directory of the WarpOS developer files>
    cmake --build build

Needs vbcc (`vc`, `vbccm68k`, `vbccppc`), `vasmm68k_mot`, `vasmppc_std`, `vlink` and python3 in the path, and
the WarpOS developer files (WarpUP 5.1; not part of this repository). `buildsupport/` holds a vbcc front-end
configuration, two small C headers and the generator of the inline call header. Result:
`build/out/ppccore.library`.

## Licence

LGPL-2.1-only, see `COPYING` (libraries of the project are LGPL so that other software can use them; drivers and programs are GPL-2.0-only). Copyright (C) 2026 SpeedUP PPC 1200 project.
Kernel code taken over from PowerPCAmiga (Copyright (c) 2019-2021 Dennis van der Boon, MIT licence)
keeps its copyright notice and permission text in the files concerned (`kernel/`); the files in
`buildsupport/` are MIT as well.
