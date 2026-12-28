/* SPDX-License-Identifier: LGPL-2.1-only
 * Copyright (C) 2026 SpeedUP PPC 1200 project
 *
 * ppccore.library, 68k side. State: first step. The kernel itself still lives inside the powerpc.library
 * of this project (https://github.com/geosone/powerpc.library); this library starts it by opening that
 * one and answers from what the kernel and the card publish: the kernel's page at FFF00000 and the card's
 * register page. The kernel is moved in here piece by piece behind this interface (see README.md).
 */
#include <exec/types.h>
#include <exec/execbase.h>
#include <exec/memory.h>
#include <exec/resident.h>
#include <exec/libraries.h>
#include <dos/dos.h>
#include <proto/exec.h>
#include "../include/ppccore/ppccore.h"

#define REG(r, decl) register decl __asm(#r)

int ppccore_not_a_program(void)
{
    return -1;
}

#define LIB_VERSION  1
#define LIB_REVISION 0
static const char lib_name[] = PPCCORE_NAME;
static const char lib_id[] = "ppccore.library 1.0 (28.12.2026) SpeedUP PPC 1200 project\r\n";

/* the card's register page and the kernel's page (docs/abi.md of the SpeedUP project) */
#define CSR_BASE    0xD0000000UL
#define CSR_ID      0x00
#define CSR_BUS_HZ  0x28
#define CSR_CPU_HZ  0x2C
#define SUP_ID      0x53555031UL
#define KPAGE       0xFFF00000UL
#define KPAGE_STATUS 0x0C               /* 'REDY' once the kernel runs */
#define KPAGE_PVR    0x28
#define KPAGE_HID1   0x2C
#define STATUS_READY 0x52454459UL

struct CoreBase {
    struct Library lib;
    UWORD pad;
    BPTR segments;
    struct ExecBase *sysbase;
    struct Library *kernel;             /* for now: the library that holds the kernel */
};

static ULONG reg(ULONG base, ULONG offset)
{
    return *(volatile ULONG *)(base + offset);
}

static struct Library *L_Open(REG(a6, struct CoreBase *base))
{
    base->lib.lib_OpenCnt++;
    base->lib.lib_Flags &= ~LIBF_DELEXP;
    return &base->lib;
}

static BPTR L_Close(REG(a6, struct CoreBase *base))
{
    base->lib.lib_OpenCnt--;
    return 0;
}

static BPTR L_Expunge(void)
{
    return 0;                           /* the PowerPC keeps running: never removed */
}

static ULONG L_Nothing(void)
{
    return 0;
}

static ULONG C_Interface(void)
{
    return PPCCORE_INTERFACE;
}

static ULONG C_Info(REG(d0, ULONG item))
{
    int running = reg(KPAGE, KPAGE_STATUS) == STATUS_READY;

    switch (item) {
    case PPCCORE_INFO_PVR:     return running ? reg(KPAGE, KPAGE_PVR) : 0;
    case PPCCORE_INFO_HID1:    return running ? reg(KPAGE, KPAGE_HID1) : 0;
    case PPCCORE_INFO_CPU_HZ:  return reg(CSR_BASE, CSR_CPU_HZ);
    case PPCCORE_INFO_BUS_HZ:  return reg(CSR_BASE, CSR_BUS_HZ);
    case PPCCORE_INFO_CPUS:    return 1;
    case PPCCORE_INFO_RUNNING: return running;
    }
    return 0;
}

static struct Library *L_Init(REG(d0, struct CoreBase *base), REG(a0, BPTR segments), REG(a6, struct ExecBase *SysBase))
{
    base->segments = segments;
    base->sysbase = SysBase;
    base->lib.lib_Node.ln_Type = NT_LIBRARY;
    base->lib.lib_Node.ln_Name = (char *)lib_name;
    base->lib.lib_Flags = LIBF_SUMUSED | LIBF_CHANGED;
    base->lib.lib_Version = LIB_VERSION;
    base->lib.lib_Revision = LIB_REVISION;
    base->lib.lib_IdString = (APTR)lib_id;
    /* only on the card: its register page answers with the card id */
    if (reg(CSR_BASE, CSR_ID) == SUP_ID)
        base->kernel = OpenLibrary((STRPTR)"powerpc.library", 17);
    if (base->kernel && reg(KPAGE, KPAGE_STATUS) == STATUS_READY)
        return &base->lib;
    if (base->kernel)
        CloseLibrary(base->kernel);
    FreeMem((UBYTE *)base - base->lib.lib_NegSize, base->lib.lib_NegSize + base->lib.lib_PosSize);
    return 0;
}

static const APTR functions[] = {
    (APTR)L_Open, (APTR)L_Close, (APTR)L_Expunge, (APTR)L_Nothing,
    (APTR)C_Interface, (APTR)C_Info,
    (APTR)-1
};

static const ULONG init_table[] = {
    sizeof(struct CoreBase), (ULONG)functions, 0, (ULONG)L_Init
};

extern const struct Resident ppccore_resident;
const struct Resident ppccore_resident __attribute__((aligned(4))) = {       /* ramlib only finds it on a long boundary */
    RTC_MATCHWORD, (struct Resident *)&ppccore_resident, (APTR)(&ppccore_resident + 1),
    RTF_AUTOINIT, LIB_VERSION, NT_LIBRARY, 0,
    (char *)lib_name, (char *)lib_id, (APTR)init_table
};
