/* SPDX-License-Identifier: AGPL-3.0-or-later */
/* Copyright (C) 2026 Anthony Charretier */
/* What LAME's configure script would say of the systems we build for: Windows, Linux and macOS, on 64-bit Intel or ARM processors. */
#ifndef GRM_LAME_CONFIG_H
#define GRM_LAME_CONFIG_H

#include <stdint.h>

#define STDC_HEADERS 1
#define HAVE_ERRNO_H 1
#define HAVE_FCNTL_H 1
#define HAVE_LIMITS_H 1
#define HAVE_STDINT_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_STRCHR 1
#define HAVE_MEMCPY 1
#define PROTOTYPES 1
#define PACKAGE "lame"
#define LAME_LIBRARY_BUILD 1
#define USE_FAST_LOG 1

typedef float ieee754_float32_t;
typedef double ieee754_float64_t;
typedef long double ieee854_float80_t;

/* A macOS build holds both processors: it is known here, file by file. */
#if defined(__x86_64__) || defined(_M_X64)
#define HAVE_XMMINTRIN_H 1
#endif

#endif
