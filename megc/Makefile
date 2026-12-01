include ../Make.conf

OUT := megc

HFILES :=\
	meg.h\
	y.tab.h\
	runetable.h

YFILES :=\
	syn.y

OFILES :=\
	meg.o\
	y.tab.o\
	lex.o\
	runetable.o

$(OUT): $(OFILES)
	$(CC) $(OFILES) -o $(OUT)

$(OFILES): $(HFILES)

y.tab.h y.tab.c:
	yacc $(YFLAGS) $(YFILES)

install: $(OUT)
	cp $(OUT) $(BIN)

clean:
	rm -f y.tab.c y.tab.h $(OFILES) $(OUT)