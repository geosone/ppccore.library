# ppccore.library

The shared PowerPC kernel of the SpeedUP PPC 1200 accelerator project for classic AmigaOS 3.x.

One kernel owns the PowerPC: card set-up, tasks, memory, interrupts and the message path to the
68k. Two libraries of equal rank are front ends of it and do not call each other:

- `powerpc.library` - the WarpOS interface (https://github.com/geosone/powerpc.library)
- `ppc.library` - the PowerUp interface (https://github.com/geosone/ppc.library)

so WarpOS and PowerUp programs can run at the same time. Only this module touches the hardware;
support for another card is added here and nowhere else.

**State: nothing implemented yet.** The kernel currently still lives inside the `powerpc.library`
fork (branch `sup1200`). It is moved here once it runs on the card and the internal interface that
both front ends need is fixed.

## Licence

LGPL-2.1-only, see `COPYING` (libraries of the project are LGPL so that other software can use them; drivers and programs are GPL-2.0-only). Copyright (C) 2026 SpeedUP PPC 1200 project.
Kernel code taken over from PowerPCAmiga (Copyright (c) 2019-2021 Dennis van der Boon, MIT licence)
keeps its copyright notice and permission text in the files concerned.
