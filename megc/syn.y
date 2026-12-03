/*
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright (c) 2026 Elizeu S. Souza
 */

%{
	#include "meg.h"
%}

%start self

%union {
	item* i;
	i64 li;
	u64 lu;
	f64 lf;
	rune lr;
	str ls;
}

/* Identifier */
%token LIDENT
/* Keywords */
%token LAND LBREAK LCASE LCONST LDEF LDEFER LELSE
%token LFALL LFALSE LFOR LGOTO LIF LLET LOF LOR
%token LRESTATE LTRUE LUSE
/* Constants */
%token LINT LUINT LFLT LBOOL LRUNE LSTR
/* Punctuators */
%token LLSH LRSH
%token LGE LLE LEQ LNE
%token LRESULT
%token LPLUSPLUS LMINUSMINUS
%token LADDASG LSUBASG LMULASG LDIVASG LREMASG
%token LANDASG LIORASG LEORASG
%token LLSHASG LRSHASG

%%

self:
   decl_list_opt {
	}