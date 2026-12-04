/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2026 spotdgtl (XDJ-1000MK2 Plus). See the LICENSE file in this folder. */
/* hx_exfat: minimal stddef.h for the bare sh-elf toolchain */
#ifndef HX_STDDEF_H
#define HX_STDDEF_H
typedef __SIZE_TYPE__ size_t;
typedef __PTRDIFF_TYPE__ ptrdiff_t;
#define NULL ((void *)0)
#define offsetof(t, m) __builtin_offsetof(t, m)
#endif
