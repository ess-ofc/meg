/*
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright (c) 2026 Elizeu S. Souza
 */

#pragma once

/* IWYU pragma: begin_exports */
#include <assert.h>
#include <ctype.h>
#include <errno.h>
#include <execinfo.h>
#include <locale.h>
#include <math.h>
#include <signal.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <threads.h>
#include <unistd.h>
#include <wchar.h>
/* IWYU pragma: end_exports */

#define local _Thread_local
#define lengthof(v) (sizeof (v) / sizeof(v[0]))

typedef char i08;
typedef short i16;
typedef int i32;
typedef long long i64;
typedef unsigned char u08;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;
typedef float f32;
typedef double f64;
typedef u32 rune;
typedef size_t size;
typedef char *str;
typedef typeof(nullptr) null;

constexpr null nil = nullptr;