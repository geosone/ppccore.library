# Compared with original WarpOS

State 2026-12-28. Emulator only: this kernel behind our powerpc.library front end on the SUP1200
model, the original WarpOS powerpc.library 16.1 on an emulated Blizzard PPC. Nothing here was seen on
hardware.

## Method

A PowerPC test object that does not judge but records what the library answers, one word per question
(`sim/fsuae/wos/w1_probe.c` in the SpeedUP tree, labels beside it). It imports nothing and calls the
functions through the library base as the published macros do. A 68k starter (`sim/fsuae/wosprobe.c`)
loads it into memory from powerpc.library, runs it with RunPPC and prints the table; its mode `k68`
asks the 68k functions instead. The same files run on both libraries and the tables are compared.

So far 132 questions on the PowerPC side in three objects (memory, pools, CopyMemPPC, lists, tag lists,
FindTaskPPC, signals, WaitTime, task priority and nice value, semaphores incl. named and unique ones,
message ports incl. named and unique ones, messages, public messages, reply ports, time functions,
GetInfo, Run68K with an exec function, Super/User, SetCache coming back, a task made with CreateTaskPPC
with its arguments, name, priority and end, a local exception handler with the large context taking a
trap and going on behind it) and 12 on the 68k side (GetCPU, GetPPCState, AllocVec32, AllocXMsg). Not yet
asked: the scheduling and snooping functions, messages between the two processors, the small exception
context, global handlers, DeleteTaskPPC on a running task.

## Errors found in this kernel and corrected

All were in the code taken over from PowerPCAmiga.

| Function | Was | Now, as the original (measured) |
|---|---|---|
| TrySemaphorePPC | success did not count the nesting; the release that followed did not come back | counts it |
| SetSignalPPC | returned the old signals without the bits of the mask | returns the old signals whole |
| AllocXMsgPPC | mn_Length rounded up to 32 (64 for a body of 16) | header + body (36) |
| FindSemaphorePPC | searched the semaphore that guards the list instead of the list: never found one | finds a semaphore added by name |
| ReplyMsgPPC | a message replied to a PowerPC port kept node type NT_MESSAGE | NT_REPLYMSG |
| GetPPCState | read "active" always: it counted the kernel's own task, the asking task and a task `ramlib_PPC` left over from the kernel's start | counts application tasks only: none = power save (1); some, all waiting = power save and active (3); one ready = active and running (6). The asking task counts once the program it runs called RunPPC itself; a shell's PowerPC side left by an earlier command does not. Measured on the original: 1 in a fresh process also when asked twice, 3 or 6 after its own RunPPC, 1 in the next command of the same shell, 6 beside the multitasking demo; the tool `ppcstate` once showed 2 after other tools, which is not reproduced here. Derived, not measured: the value 3 as the rule for "all waiting" (seen once beside one 6), and looking at a ready task twice. Side effect: any LoadSeg by a running program, not only a shell loading its next command, takes that program's PowerPC side out of the count until its next RunPPC |
| library start | starting the kernel's clean-up task left a PowerPC mirror task of the loading process (ramlib) waiting for ever, with its stack | that task is ended right after the start |
| AllocXMsg (68k) | no room counted for the message header; mn_Length = rounded body | header + body, room for both |

## Differences that remain

| Subject | Original 16.1 | This kernel |
|---|---|---|
| AllocVecPPC with alignment 0 | 8-byte aligned | 32-byte aligned |
| FindTagItemPPC for the first tag of a list that also holds TAG_IGNORE and TAG_MORE entries | did not return that item | returns it. Measured: equal in a plain list of three tags; different in that one list. Which entry causes it is not separated yet |
| GetInfo / GetCPU values | 603e board of the emulation | 750 of our model |

Everything else asked answers the same on both, among it: nested and shared semaphore attempts,
message node types, CmpTimePPC's sign, AddTimePPC/SubTimePPC carry.

The first runs asked FindNamePPC and FindSemaphorePPC with a node in the wrong layout (name at offset
12 instead of 10); with the right one FindNamePPC answers the same on both.

## Loader: files that are no AmigaOS load files (2026-12-29)

The LoadSeg patch taken over with the kernel tried every file itself and answered "cannot be loaded" for
anything that was not an AmigaOS load file, so patches installed before it never saw the file. A PowerUP
ELF program then started only until the first WarpOS program had run. It now looks at the first long word
and passes everything but a load file (0x000003F3) on. [tested: emulator]


## The WarpOS environment variables (2026-12-29)

The WarpOS guide lists the variables under `ENV:powerpc/` that the WarpUP installer sets. What this
kernel does with each:

| Variable | Here |
|---|---|
| `crashfile` | read at the time of a crash: the report goes to the named file (usually a console window); a leading semicolon means no report; without the variable a built-in console window is used. The file is closed after writing (the code taken over left it open). |
| `alertfile` | system messages that come with a crash packet (semaphore in illegal state, out of memory, memory corruption and the like) go to the named file instead of a requester; leading semicolon: nowhere; without the variable the requester stays. |
| `debug` | read beside `sonnet/Debug`, the larger value counts [derived, untested: that the levels mean the same as on WarpOS is not checked]. |
| `EnAlignExc` | read beside `sonnet/EnAlignExc`, the larger value counts. Not in the guide's list; the WarpUP history file says it disables the handler for odd floating-point accesses. The switch of the code taken over does the same: when set, an alignment exception goes to the exception handlers instead of being carried out by the kernel [derived from the code and that sentence; untested]. |
| `Terminator`, `nopatch`, `HideWarning`, `noPPC` | not read [decided]: they deal with a foreign ppc.library or a missing PowerPC; here both front ends sit on one kernel. |
| `memprot`, `earlyterm`, `seginfo`, `gfxaddr`, `force` | not read [open]. |

[tested: emulator, installed AmigaOS 3.9] With `alertfile` and `crashfile` set to plain files the
`semcorrupt` demo leaves the line "PPC Semaphore in illegal state" in the first and the register report in
the second; a crashing PowerUP object (`sim/fsuae/pup/t7_crash.c`) leaves its report in the crash file;
with a semicolon in front of both names a crash writes nothing, and programs start afterwards.
Difference to the original that stays: on `semcorrupt` the original writes only a message ("Alert at
'ReleaseSemaphore' ...") and no register report; here both are written, with our own wording.
With the values the WarpUP installer writes (two console windows) `semcorrupt` opens a window "WarpOS -
System Message" with the message and a window "WarpOS - PowerPC Exception" with the report [seen on a
screenshot].

## Stack of a task (2026-12-29)

The kernel sizes a task's PowerPC stack by the 68k stack of the process that calls RunPPC: that size
with 512 KiB added in as a bit (so 512 KiB at least), plus a reserve. `showtasks` shows 540672 for a
16 KiB 68k stack and 924288 for a 400000 byte one [measured]. There is no guard below the stack: a test
program that used more than its stack came back without a crash [measured], so an overflow goes into
whatever lies below. `ChangeStackPPC` enlarges the stack of the running task; ppc.library uses it for
`PPCTASKTAG_STACKSIZE` and a task asked for with 3000000 bytes shows 3000064 [measured].

## Two hangs known of the original 16.1, asked of this kernel (2026-12-29)

The Aminet readme of a patch for the original powerpc.library 16.1 describes two hangs: a signal that
arrives while other 68k signals for a PowerPC task are queued can be lost (a lost answer to Run68K makes
the task wait for ever), and the first RunPPC after a boot can stay without answer. Tests of our own
(`sim/fsuae/wos/w5_signal.c` and the "storm" mode of `sim/fsuae/wosprobe.c` in the main project), emulator
only:

- **Signals during Run68K:** 20000 Run68K calls while a second 68k process signals the caller 50 times a
  second. This kernel: all 20000 calls answered correctly, the signals arrive on the PowerPC side. The
  original 16.1 on the emulated Blizzard PPC: stops after 2411 calls. So the test meets the described
  error, and this kernel does not have it (its signal paths add to the pending signals).
- **First RunPPC after a boot:** 10 cold boots with a PowerPC call as the first command: 10 of 10 through.
  Ten boots do not exclude a rare race.
- **Observed besides:** when the 68k process signals without any pause, the PowerPC side nearly stops
  (about one call in several seconds; it does not hang). Every foreign signal is passed on as one
  interrupt of its own. Whether this matters outside the emulator is not known. [open]

## The kernel's start moves the stack of the task that loads libraries (2026-12-29)

Found in the emulator while the card ROM's loader module started this library from the ROM, nested inside
the start of `ppc.library`: the loader's inner function wrote 1 through a pointer to a variable of its
caller, and the caller then read 0.

Cause: this kernel, by design taken over from PowerPCAmiga. Near the end of its start `ChangeStackRamLib`
(`kernel/functions68k.s`) gives the running task a stack of 16 KiB when it has less: it allocates the
new one, copies the used part of the old one and sets the stack pointer and the task's limits. The task
is the system's library loader (ramlib; 2 KiB of stack under Kickstart 3.1, 4 KiB under 3.2), also when
the library comes from the card ROM: measured, the start ran on a 4096-byte stack while the program that
opened the library had 30000. A program that opens the library is therefore not touched.

What follows for everything that is on that stack above the kernel's start (the code that called
`OpenLibrary()` or `InitResident()` for it from inside the loader task - the card ROM's loader module,
`ppc.library`'s start):

- values in its stack frames are copied and stay right;
- pointers into the old stack that it made before go stale: reads through them still see the old
  contents (the old stack is not freed), writes through them are lost. That was the case found: the
  inner function held a pointer to its caller's variable on the old stack (400FB462) and the caller
  read its copy on the new one (40129072). Followed with a log of every 68k write to both addresses
  (development aid in the emulator, `SUP1200_WATCH`); the same under Kickstart 3.1 and 3.2, with and
  without the MMU.

Rule: code that can run in the loader task around the start of this library hands nothing back through
a pointer into a caller's frame (the card ROM's loader uses registers).

Corrected on the way: the routine copied from the task's saved stack pointer (`TC_SPREG`), which is the
value from when the task last lost the processor, not the current one. Had that been above the current
stack pointer, the newest part of the stack would not have been copied. It copies from the current stack
pointer now. [No failure from this was seen.]
