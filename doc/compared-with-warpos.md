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

So far 74 questions on the PowerPC side (memory, pools, CopyMemPPC, lists, tag lists, FindTaskPPC,
signals, WaitTime, task priority, semaphores, message ports and messages, time functions, GetInfo) and
12 on the 68k side (GetCPU, GetPPCState, AllocVec32, AllocXMsg). Not yet asked: tasks, Run68K, exception
handlers, Super/User, the scheduling and snooping functions, named ports, cache functions.

## Errors found in this kernel and corrected

All three were in the code taken over from PowerPCAmiga.

| Function | Was | Now, as the original (measured) |
|---|---|---|
| TrySemaphorePPC | success did not count the nesting; the release that followed did not come back | counts it |
| SetSignalPPC | returned the old signals without the bits of the mask | returns the old signals whole |
| AllocXMsgPPC | mn_Length rounded up to 32 (64 for a body of 16) | header + body (36) |
| AllocXMsg (68k) | no room counted for the message header; mn_Length = rounded body | header + body, room for both |

## Differences that remain

| Subject | Original 16.1 | This kernel |
|---|---|---|
| AllocVecPPC with alignment 0 | 8-byte aligned | 32-byte aligned |
| FindTagItemPPC for the first tag of a list | did not return that item | returns it |
| GetPPCState with no PowerPC program running | 1 | 2 |
| GetInfo / GetCPU values | 603e board of the emulation | 750 of our model |

Everything else asked answers the same on both, among it: nested and shared semaphore attempts,
message node types, CmpTimePPC's sign, AddTimePPC/SubTimePPC carry.

Open: FindNamePPC and FindSemaphorePPC did not return the node asked for on either library. Equal, but
unexpected; the question itself has to be checked before anything is concluded from it.
