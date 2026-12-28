/* SPDX-License-Identifier: MIT */
/* Copyright (C) 2026 SpeedUP PPC 1200 project */
/* Freestanding <stdarg.h> for vbcc, m68k only (arguments on the stack, as
 * described in the vbcc manual, m68k chapter). Not valid for vbccppc. */
#ifndef SPEEDUP_VBCC_STDARG_H
#define SPEEDUP_VBCC_STDARG_H
#ifndef __M68K__
#ifndef __m68k__
#ifdef __PPC__
#error this stdarg.h is for the m68k code generator only
#endif
#endif
#endif
typedef unsigned char *va_list;
#define __va_align(type) (__alignof(type) >= 4 ? __alignof(type) : 4)
#define __va_do_align(vl, type) ((vl) = (unsigned char *)((((unsigned)(vl)) + __va_align(type) - 1) / __va_align(type) * __va_align(type)))
#define __va_mem(vl, type) (__va_do_align((vl), type), (vl) += sizeof(type), ((type *)(vl))[-1])
#define va_start(ap, lastarg) ((ap) = (va_list)(&lastarg + 1))
#define va_arg(vl, type) __va_mem(vl, type)
#define va_end(vl) ((vl) = 0)
#define va_copy(new, old) ((new) = (old))
#endif
