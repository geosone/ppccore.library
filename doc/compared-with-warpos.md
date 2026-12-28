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
| GetPPCState | read "active" always: it counted the kernel's own task, the asking task and a task `ramlib_PPC` left over from the kernel's start | counts application tasks only, as published: none = power save, waiting ones = active, ready ones = active and running. Original WarpOS keeps a task `ProcessManagerPPC` once a PowerPC program ran and reads "active" from then on; here the answer goes back to "power save" when the last program has ended |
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
