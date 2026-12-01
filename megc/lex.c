/*
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright (c) 2026 Elizeu S. Souza
 */

#include "runetable.h"
#include "y.tab.h"

local loc lc;
local char *buf;
local size sz, off;
local rune ch;
local u32 line = 1, col;
local tabl kwmap, strmap;

static const struct {
	str k;
	size n;
	i32 *tk;
} KWV[] = {
	{"and", 3, &(i32){LAND}},
	{"break", 5, &(i32){LBREAK}},
	{"case", 4, &(i32){LCASE}},
	{"const", 5, &(i32){LCONST}},
	{"def", 3, &(i32){LDEF}},
	{"defer", 5, &(i32){LDEFER}},
	{"else", 4, &(i32){LELSE}},
	{"fall", 4, &(i32){LFALL}},
	{"false", 5, &(i32){LFALSE}},
	{"for", 3, &(i32){LFOR}},
	{"goto", 4, &(i32){LGOTO}},
	{"if", 2, &(i32){LIF}},
	{"let", 3, &(i32){LLET}},
	{"of", 2, &(i32){LOF}},
	{"or", 2, &(i32){LOR}},
	{"restate", 7, &(i32){LRESTATE}},
	{"true", 4, &(i32){LTRUE}},
	{"use", 3, &(i32){LUSE}}
};

static size runesz(u08 byte);
static size utf8tor(size roff, rune *r);
static void next();

void
lexinit() {
	FILE *f = nil;
	size i = 0;

	f = fopen(file, "r");
	if(f == nil)
		fatl(
			nil,
			"file %s, “%s”",
			file,
			strerror(errno)
		);

	fseek(f, 0, SEEK_END);
	sz = ftell(f);
	buf = all(sz + 1);
	buf[sz] = 0;

	fseek(f, 0, SEEK_SET);
	fread(buf, sz, 1, f);
	fclose(f);

	next();	 // Get the first rune.

	/* Initialise all keywords. */
	for(; i < lengthof(KWV); i++) {
		auto v = &KWV[i];
		item *k;

		k = mapitem(&kwmap, v->k, v->n);
		k->data = v->tk;
	}
}

loc
getloc() {
	return lc;
}

static size
runesz(u08 byte) {
	if((byte & 0x80) == 0x00)
		return 1;
	if((byte & 0xe0) == 0xc0)
		return 2;
	if((byte & 0xf0) == 0xe0)
		return 3;
	if((byte & 0xf8) == 0xf0)
		return 4;

	return 0;
}

static size
utf8tor(size roff, rune *r) {
	if(roff >= sz) {
		/* Not an error, it's just EOF.
		 */
		ch = 0;
		return 0;
	}

	size w = runesz(buf[roff]);
	if(w == 0) {
		erro(
			&lc,
			"Invalid unicode character."
		);
		return 1;
	}

	if(w > sz - roff) {
		erro(&lc, "Invalid rune size.");
		return 1;
	}

	if(roff >= sz) {
		*r = 0;
		return 1;
	}

	*r = 0;
	char *p = &buf[roff];
	switch(w) {
	case 1:
		*r = *p;
		break;
	case 2:
		*r = ((u32) p[0] & 0x1f) << 6 |
			((u32) p[1] & 0x3f);
		break;
	case 3:
		*r = ((u32) p[0] & 0x0f) << 12 |
			((u32) p[1] & 0x3f) << 6 |
			((u32) p[2] & 0x3f);
		break;
	case 4:
		*r = ((u32) p[0] & 0x07) << 18 |
			((u32) p[1] & 0x3f) << 12 |
			((u32) p[2] & 0x3f) << 6 |
			((u32) p[3] & 0x3f);
		break;
	}

	return w;
}

static size
rtoutf8(rune r, char *buf) {
	if(r < 0x7f) {
		buf[0] = r;
		return 1;
	}
	if(r < 0x7ff) {
		buf[0] = (r >> 6) | 0xc0;
		buf[1] = (r & 0x3f) | 0x80;
		return 2;
	}
	if(r < 0xffff) {
		if(r >= 0xd800 && r <= 0xdfff)
			return 0;
		buf[0] = (r >> 12) | 0xe0;
		buf[1] =
			((r >> 6) & 0x3f) | 0x80;
		buf[2] = (r & 0x3f) | 0x80;
		return 3;
	}
	if(r < 0x10ffff) {
		buf[0] = (r >> 18) | 0xf0;
		buf[1] =
			((r >> 12) & 0x3f) | 0x80;
		buf[2] =
			((r >> 6) & 0x3f) | 0x80;
		buf[3] = (r & 0x3f) | 0x80;
		return 4;
	}
	return 0;
}

static void
next() {
	off += utf8tor(off, &ch);
	if(ch == '\n') {
		line++;
		col = 0;
		return;
	}
	col++;
}

static i32
lident() {
	str beg = &buf[off - 1];
	size sz = off;
	item *i;

	while(isridcontinue(ch))
		next();
	sz = off - sz;
	i = getitem(&kwmap, beg, sz);
	if(i != nil)
		return *(i32 *) i->data;

	yylval.i = addsym(beg, sz);
	return LIDENT;
}

static i32
lnum() {
	constexpr size MAX = 256;
	char buf[MAX];
	size n = 0;
	str p = buf, e = p;
	u32 base = 10;
	str basename = "decimal";
	bool inv = false;
	bool sep = false;
	i32 tok = LINT;
	u32 v;
	loc l;

	if(ch == '0') {
		buf[n++] = '0';
		next();
		switch(ch) {
		case 'x':
			buf[n++] = 'x';
			next();
			base = 16;
			basename = "hexadecimal";
			break;
		case 'o':
			buf[n++] = 'o';
			next();
			base = 8;
			basename = "octal";
			break;
		case 'b':
			buf[n++] = 'b';
			next();
			base = 2;
			basename = "binary";
			break;
		}
	}

	for(;; next()) {
		l.l = line;
		l.c = col;

		switch(ch) {
		case '0':
		case '1':
		case '2':
		case '3':
		case '4':
		case '5':
		case '6':
		case '7':
		case '8':
		case '9':
			v = ch - '0';
			if(v >= base)
				inv = true;
			break;
		case 'a':
		case 'b':
		case 'c':
		case 'd':
		case 'e':
		case 'f':
			v = 10;
			v += ch - 'a';
			if(v >= base)
				inv = true;
			break;
		case '.':
			tok = LFLT;
			if(n < MAX)
				buf[n++] = '.';
		case '_':
			if(sep)
				erro(
					&l,
					"consecutive separators"
				);
			sep = true;
			continue;
		case 'E':
			if(tok != LFLT)
				erro(
					&l,
					"E in an integer constant"
				);
			next();
			if(n < MAX) {
				if(base == 16)
					buf[n++] = 'P';
				else
					buf[n++] = 'E';
			}
			switch(ch) {
			case '-':
				if(n < MAX)
					buf[n++] = '-';
			case '+':
				next();
			}

			for(;; next()) {
				switch(ch) {
				case '0':
				case '1':
				case '2':
				case '3':
				case '4':
				case '5':
				case '6':
				case '7':
				case '8':
				case '9':
					if(n < MAX)
						buf[n++] = ch;
					break;
				case '_':
					if(sep)
						erro(
							&lc,
							"consecutive separators"
						);
					sep = true;
					continue;
				default:
					goto end;
				}
				sep = false;
			}
		default:
			goto end;
		}

		if(n < MAX)
			buf[n++] = ch;
		sep = false;
	}

end:
	if(tok == LINT && ch == 'u')
		tok = LUINT;

	if(n == MAX) {
		erro(&lc, "constant too long");
		return tok;
	}
	if(inv) {
		erro(
			&lc,
			"invalid %s constant",
			basename
		);
		return tok;
	}

	/* strtoull does not support 0o */
	if(base == 8)
		p += 2;

	switch(tok) {
	case LINT:
		yylval.li =
			strtoull(p, &e, base);
		if(e == p)
			erro(
				&lc,
				"strtoull: %s",
				strerror(errno)
			);
		return LINT;
	case LUINT:
		yylval.li =
			strtoull(p, &e, base);
		if(e == p)
			erro(
				&lc,
				"strtoull %s",
				strerror(errno)
			);
		return LUINT;
	case LFLT:
		if(base != 10 && base != 16) {
			erro(
				&lc,
				"%s floating constant",
				basename
			);
			yylval.lf = 0;
			return LFLT;
		}
		yylval.lf = strtod(p, &e);
		if(e == p)
			erro(
				&lc,
				"strtod: %s",
				strerror(errno)
			);
		return LFLT;
	default:
		panic(
			"lnum(), this panic"
			" would be unreachable"
		);
	}
}

static rune
scape() {
	next();	 // Skips '\\'
	switch(ch) {
	case '\\':
		next();
		return '\\';
	case '\'':
		next();
		return '\'';
	case '"':
		next();
		return '"';
	case '?':
		next();
		return '\?';
	case 'a':
		next();
		return '\a';
	case 'b':
		next();
		return '\b';
	case 'f':
		next();
		return '\f';
	case 'n':
		next();
		return '\n';
	case 'r':
		next();
		return '\r';
	case 't':
		next();
		return '\t';
	case 'v':
		next();
		return '\v';
	case 'u':
		rune r = 0;
		size i = 0;
		while(i++ < 4) {
			r *= 16;

			switch(ch) {
			case '0':
			case '1':
			case '2':
			case '3':
			case '4':
			case '5':
			case '6':
			case '7':
			case '8':
			case '9':
				r += ch - '0';
				break;
			case 'a':
			case 'b':
			case 'c':
			case 'd':
			case 'e':
			case 'f':
				r += 10;
				r += ch - 'a';
				break;
			default:
				erro(
					&lc,
					"expexted hexadecimal digit"
				);
				return '\0';
			}
		}
		return r;
	default:
		erro(&lc, "invalid escape");
		return '\0';
	}
}

static void
lstr() {
	constexpr size MAX = 1024;
	char buf[1024];
	size n = 0;
	item *i;

	next();	 // skips '"'
	for(; ch != '"'; next()) {
		if(ch == 0 || ch == '\n') {
			erro(
				&lc,
				"unterminated string"
			);
			break;
		}

		if(ch == '\\') {
			rune s = scape();
			if(n < MAX)
				buf[n++] = s;
			continue;
		}

		if(MAX - n >= 4) {
			n += rtoutf8(ch, buf + n);
		}
	}

	next();
	if(n >= MAX - 4)
		panic("lstr(), buffer ovf");

	buf[n++] = 0;

	i = mapitem(&strmap, buf, n);
	yylval.ls = (str) i->val;
}

static void
lrune() {
	rune r;

	next();	 // skips '\''
	r = ch;
	if(r == '\'') {
		next();
		erro(&lc, "incomplete rune");
		return;
	}

	if(r == '\\')
		r = scape();
	next();
	if(ch != '\'')
		erro(&lc, "unterminated rune");
	yylval.lr = r;
}

i32
yylex() {
	static i32 prev;
	i32 r;

begin:
	lc.l = line;
	lc.c = col;

	while(isrspace(ch))
		next();

	if(isridstart(ch))
		return lident();

	switch(ch) {
	case 0:
		r = 0;
		break;
	case '\n':
		next();
		switch(prev) {
		case '}':
		case ']':
		case ')':
		case '_':
		case '.':
		case LPLUSPLUS:
		case LMINUSMINUS:
		case LIDENT:
		case LINT:
		case LUINT:
		case LFLT:
		case LRUNE:
		case LSTR:
		case LBREAK:
		case LRESTATE:
		case LFALL:
			r = ',';
			break;
		default:
			goto begin;
		}
		break;
	case '\\':
		next();
		if(ch == '\\') {
			next();
			while(ch != '\n')
				next();
			goto begin;
		}
		while(ch != '\\') {
			if(ch == 0)
				fatl(
					&lc,
					"unterminated comment"
				);
			next();
		}
		next();
		goto begin;
	case '0':
	case '1':
	case '2':
	case '3':
	case '4':
	case '5':
	case '6':
	case '7':
	case '8':
	case '9':
		return lnum();
	case '"':
		lstr();
		return LSTR;
	case '\'':
		lrune();
		return LRUNE;
	case '+':
		next();
		switch(ch) {
		case '-':
			next();
			r = LPLUSPLUS;
			break;
		case '=':
			next();
			r = LADDASG;
			break;
		default:
			r = '+';
			break;
		}
	case '-':
		next();
		switch(ch) {
		case '-':
			next();
			r = LMINUSMINUS;
			break;
		case '=':
			next();
			r = LSUBASG;
			break;
		default:
			r = '-';
			break;
		}
	case '*':
		next();
		if(ch == '=') {
			next();
			r = LMULASG;
			break;
		}
		r = '*';
		break;
	case '/':
		next();
		if(ch == '=') {
			next();
			r = LDIVASG;
			break;
		}
		r = '/';
		break;
	case '%':
		next();
		if(ch == '=') {
			next();
			r = LREMASG;
			break;
		}
		r = '%';
		break;
	case '&':
		next();
		if(ch == '=') {
			next();
			r = LANDASG;
			break;
		}
		r = '&';
		break;
	case '|':
		next();
		if(ch == '=') {
			next();
			r = LIORASG;
			break;
		}
		r = '|';
		break;
	case '^':
		next();
		if(ch == '=') {
			next();
			r = LEORASG;
			break;
		}
		r = '^';
		break;
	case '!':
		next();
		if(ch == '=') {
			next();
			r = LNE;
			break;
		}
		r = '!';
		break;
	case '=':
		next();
		switch(ch) {
		case '=':
			next();
			r = LEQ;
			break;
		case '>':
			next();
			r = LRESULT;
			break;
		default:
			r = '=';
			break;
		}
	case '<':
		next();
		switch(ch) {
		case '<':
			next();
			if(ch == '=') {
				next();
				r = LLSHASG;
				break;
			}
			r = LLSH;
			break;
		case '=':
			next();
			r = LLE;
			break;
		default:
			r = '<';
			break;
		}
	case '>':
		next();
		switch(ch) {
		case '>':
			next();
			if(ch == '=') {
				next();
				r = LRSHASG;
				break;
			}
			r = LRSH;
			break;
		case '=':
			next();
			r = LGE;
			break;
		default:
			r = '>';
			break;
		}
	case '{':
	case '}':
	case '[':
	case ']':
	case '(':
	case ')':
	case ':':
	case ';':
	case ',':
	case '.':
	case '_':
	case '$':
		r = ch;
		next();
		break;
	default:
		fatl(&lc, "invalid rune");
	}

	return r;
}