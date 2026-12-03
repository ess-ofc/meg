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
typedef struct err err;
typedef typeof(nullptr) null;
typedef struct item item;
typedef struct tabl tabl;
typedef struct mem mem;
typedef struct loc loc;

constexpr null nil = nullptr;

typedef enum typek typek;
typedef enum declk declk;
typedef enum exprk exprk;
typedef enum stmtk stmtk;
typedef struct type type;
typedef struct decl decl;
typedef struct expr expr;
typedef struct stmt stmt;
typedef struct scop scop;

struct item {
	item *nx;
	u64 h;
	size len;
	void *data;
	u08 val[];
};

struct tabl {
	item **m;
	item *fs, *ls;	// first, last
	size sz, n;
};

struct mem {
	mem *p;
	alignas(8) u08 v[];
};

struct loc {
	u32 l, c;
};

enum typek {
	TNONE,
	TINT,
	TUINT,
	TFLT,
	TBOOL,
	TPTR,
	TFUNC,
	TSTRUC,
	TARRAY,
	TUNIT,
	TTYPE
};

struct type {
	typek k;
	loc l;

	expr *e;  // results in the type
	size sz;
	type *ty;
	scop *sc;
	expr *ne;
	i32 n;	// 0 for dynamic arrays
};

/* meg.c */

extern bool flag[256];
extern scop *mag;
extern decl *supreme;
extern local str file;
extern local decl *self;

void yyerror(str s, ...);
[[noreturn]] void panic(str s, ...);
[[noreturn]]
void fatl(loc *l, str s, ...);
void erro(loc *l, str s, ...);
void warn(loc *l, str s, ...);
void cont(str s, ...);
void *all(size n);
item *addsym(str s, size n);
item *mapitem(tabl *t, void *p, size n);
item *getitem(tabl *t, void *p, size n);

/* lex.c */

void lexinit();
loc getloc();
i32 yylex();