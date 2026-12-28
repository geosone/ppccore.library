# ppccore.library

The shared PowerPC kernel of the SpeedUP PPC 1200 accelerator project for classic AmigaOS 3.x.

One kernel owns the PowerPC: card set-up, tasks, memory, interrupts and the message path to the
68k. Two libraries of equal rank are front ends of it and do not call each other:

- `powerpc.library` - the WarpOS interface (https://github.com/geosone/powerpc.library)
- `ppc.library` - the PowerUp interface (https://github.com/geosone/ppc.library)

so WarpOS and PowerUp programs can run at the same time. Only this module touches the hardware;
support for another card is added here and nowhere else.

## State (2026-12-28): first step, the kernel has not moved yet

Tried in an emulator only (FS-UAE with a model of the card); nothing has run on hardware.

- The kernel still lives inside the `powerpc.library` of this project. **The dependency is therefore still the
  wrong way round:** this library starts the kernel by opening `powerpc.library` and answers from what the
  kernel and the card publish (the kernel's page at FFF00000, the card's register page). The aim is the
  opposite - the kernel here, and both front ends opening this library.
- What exists: the library frame and two functions (`include/ppccore/ppccore.h`): `CoreInterface` (-30) and
  `CoreInfo` (-36: processor version, core and bus clock, processor count, HID1, kernel running).
- Shown in the emulator: `ppc.library` (through this library) and `powerpc.library` open in one session, in
  either order; a PowerUP program reads the processor data while a WarpOS program runs PowerPC code.
- Open: the two processor words in the kernel's page (offsets 0x28, 0x2C) lie in a line the PowerPC keeps
  writing and caches; whether the 68k reads them reliably on the real card (no bus snooping) is not shown -
  the emulator has no data cache.

Next steps, each with the existing tests unchanged: cut the kernel's use of the WarpOS jump table, split the
library base of `powerpc.library` into kernel state and WarpOS front end, take the WarpOS argument structure
out of the message frame between the processors; then move the kernel here.

## Build

    cmake -S . -B build && cmake --build build

Needs `m68k-amigaos-gcc` (cache variable `M68K_BIN`, default `/opt/amiga/bin`). Result: `build/out/ppccore.library`.

## Licence

LGPL-2.1-only, see `COPYING` (libraries of the project are LGPL so that other software can use them; drivers and programs are GPL-2.0-only). Copyright (C) 2026 SpeedUP PPC 1200 project.
Kernel code taken over from PowerPCAmiga (Copyright (c) 2019-2021 Dennis van der Boon, MIT licence)
keeps its copyright notice and permission text in the files concerned.
