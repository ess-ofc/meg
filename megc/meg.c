/*
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright (c) 2026 Elizeu S. Souza
 */

#include "meg.h"

#include <xxh3.h>

static str USAGE =
	"The Meg compiler\n\n"
	"usage:\n"
	"   It compiles the file main.meg"
	" that must be in this folder"
	" automatically.\n\n"
	"   megc [-d]\n\n"
	"flags:\n"
	"   -d debug information.\n";

bool flag[256];
mem *blocks;
size allted, nblock;
scop *mag;
decl *supreme;
local str file = "";
local decl *self;
local tabl strpool;

static void init(), dnit();
static i32 run(str file);

i32
main(i32 c, str v[]) {
	i32 i = 1;
	str f = v[i];

	for(; i < c; i++) {
		if(*f != '-')
			fatl(
				nil,
				"%s is not a flag",
				f
			);

		switch(*++f) {
		case 'd':
			flag['d'] = true;
			break;
		default:
			puts(USAGE);
			exit(0);
		}
	}

	return run("main.meg");
}

static i32
run(str src) {
	file = src;

	init();
	lexinit();
	while(yylex() != '\0')
		;

	dnit();
	return 0;
}

static void
init() {
	if(flag['d']) {
		printf("compiling %s\n", file);
	}
}

static void
dnit() {
	if(flag['d']) {
		printf(
			"all() debug:\n"
			"   %zu bytes\n"
			"   %zu blocks\n",
			allted,
			nblock
		);
	}

	while(blocks != nil) {
		mem *p = blocks->p;
		free(blocks);
		blocks = p;
	}
}

void *
all(size n) {
	mem *m;

	m = malloc(sizeof(*m) + n);
	m->p = blocks;
	blocks = m;
	allted += n;
	nblock++;

	memset(m->v, 0, n);
	return m->v;
}

void
panic(str s, ...) {
	va_list va;
	va_start(va);

	printf("[ Panic! ] ");
	vprintf(s, va);
	puts("");

	va_end(va);
	abort();
}

void
fatl(loc *l, str s, ...) {
	va_list va;

	if(l != nil)
		printf(
			"in %s, %u:%u ",
			file,
			l->l,
			l->c
		);
	va_start(va);

	printf("fatal: ");
	vprintf(s, va);
	puts("");

	va_end(va);
	exit(1);
}

void
yyerror(str s, ...) {
	loc l = getloc();
	va_list va;

	printf(
		"in %s, %u:%u ", file, l.l, l.c
	);
	va_start(va);

	printf("syntax error: ");
	vprintf(s, va);
	puts("");

	va_end(va);
}

void
erro(loc *l, str s, ...) {
	va_list va;

	if(l != nil)
		printf(
			"in %s, %u:%u ",
			file,
			l->l,
			l->c
		);
	va_start(va);

	printf("error: ");
	vprintf(s, va);
	puts("");

	va_end(va);
}

void
warn(loc *l, str s, ...) {
	va_list va;

	if(l != nil)
		printf(
			"in %s, %u:%u ",
			file,
			l->l,
			l->c
		);
	va_start(va);

	printf("warning: ");
	vprintf(s, va);
	puts("");

	va_end(va);
}

void
cont(str s, ...) {
	va_list va;
	va_start(va);

	vprintf(s, va);
	puts("");

	va_end(va);
}

item *
addsym(str s, size n) {
	return mapitem(&strpool, s, n);
}

item *
mapitem(tabl *t, void *p, size n) {
	item *i;
	u64 h, psl = 0;
	size pos;

	if(t->sz == 0) {
		t->sz = 64;
		t->m =
			all(sizeof(*t->m) * t->sz);
	} else if(
		(f64) t->n / t->sz > 0.80
	) {
		i = t->fs;
		t->n = 0;
		t->sz *= 16;
		t->m =
			all(sizeof(*t->m) * t->n);

		for(; i != nil; i = i->nx) {
			pos = i->h;
			for(;; pos++) {
				pos &= t->sz - 1;

				if(t->m[pos] != nil) {
					t->m[pos] = i;
					break;
				}
			}
		}
	}

	h = XXH3_64bits(p, n);
	pos = h;
	for(;; pos++, psl++) {
		pos &= t->sz - 1;
		i = t->m[pos];

		if(i == nil) {
			i = all(sizeof(*i) + n);
			memcpy(i->val, p, n);
			i->h = h;
			i->len = n;
			if(t->fs == nil)
				t->fs = i;
			i->nx = t->ls;
			t->ls = i;
			t->m[pos] = i;
			return i;
		}

		if(i->len == n && i->h == h) {
			return i;
		}
	}
}

item *
getitem(tabl *t, void *p, size n) {
	u64 h;
	size pos;
	item *i;

	h = XXH3_64bits(p, n);
	pos = h;
	for(;; pos++) {
		pos &= t->sz - 1;
		i = t->m[pos];

		if(i == nil)
			return nil;

		if(i->len == n && i->h == h) {
			return i;
		}
	}
}
