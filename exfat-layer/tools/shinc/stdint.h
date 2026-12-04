/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2026 spotdgtl (XDJ-1000MK2 Plus). See the LICENSE file in this folder. */
/* hx_exfat: minimal stdint.h for the bare sh-elf toolchain (no C library headers); SH-4 little-endian, 32-bit long */
#ifndef HX_STDINT_H
#define HX_STDINT_H
typedef signed char int8_t; typedef unsigned char uint8_t;
typedef short int16_t; typedef unsigned short uint16_t;
typedef int int32_t; typedef unsigned int uint32_t;
typedef long long int64_t; typedef unsigned long long uint64_t;
typedef unsigned long uintptr_t; typedef long intptr_t;
#endif
