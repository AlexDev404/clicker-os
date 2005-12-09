# make file for lexical tools.
CC=gcc
LEX=flex
LEXFLAGS=-Cf -t
CFLAGS= -I ../head -I ../head/shared
DEBUG=
LDFLAGS=
BINDIR=../bin
INDIR=../in
OUTDIR=../out
HEADERS=../head/shared/*.h ../head/global.h
OBJECTS=aux2lex filtre 
AUXFILE=../../gram/all.aux
TESTAUXFILE=../in/tst.aux
LEXFILE=lex
RM=rm

all: tools data
	@ echo 'done with lex ;-)'
test: $(TESTAUXFILE) compress.c
	@ echo '* tools.lex.data'
	@ ./aux2lex $(TESTAUXFILE)
	@ $(MAKE) subdata

data: $(INDIR)/$(LEXFILE).lex ../out/todo.h subdata $(AUXFILE)
	@ echo "$(INDIR)/$(LEXFILE)"

$(INDIR)/$(LEXFILE).lex: $(AUXFILE)
	@ echo '* tools.lex.data'
	@ echo '(1) creating lex file from .aux  ...'
	@ ./aux2lex $(AUXFILE)

../out/todo.h: $(AUXFILE)
	@ echo '* tools.lex.data'
	@ echo '(1) creating lex file from .aux  ...'
	@ ./aux2lex $(AUXFILE)

subdata: ../out/DFADta.h
	@ echo '(X) done. Lexical Analyser generated.'

../out/DFADta.h: $(INDIR)/$(LEXFILE).lex compress.c
	@ echo '(2) lexifying and (3) extracting ...'
	$(LEX) $(LEXFLAGS) $(INDIR)/$(LEXFILE).lex | ./filtre >$(OUTDIR)/raw.h
	@ echo '(4) compressing ...'
	@ $(CC) $(CFLAGS) $(DEBUG) -o compress compress.c
	@ ./compress >$(OUTDIR)/DFADta.h

tools: $(OBJECTS)
	@ echo '* tools.lex.tools'
# generating .aux -> .lex filtre (stage 1 of lexmaker)
aux2lex : aux2lex.c
	@ echo "  Generating aux2lex filter ..."
	@$(CC) $(CFLAGS) $(DEBUG) -o aux2lex aux2lex.c

# generating lex output filter (stage 3 of lexmaker)
filtre: ../in/filtre.lex
	@ echo '  Generating lex output filter'
#	@ $(LEX) $(INDIR)/filtre.lex >$ filtre.c
	@ $(CC) filtre.c -o filtre
clean:
	@ echo '* tools.lex.clean'
	@ echo '  Cleaning object files ...'
	@ -$(RM) *.o 2>/dev/null
	@ -$(RM) aux2lex 2>/dev/null
	@ -$(RM) compress 2>/dev/null
	@ -$(RM) filtre 2>/dev/null
	@ echo '  Cleaning backup files...'
	@ -$(RM) *~ 2>/dev/null
	@ -$(RM) lex.yy.c 2>/dev/null
	@ echo '* tools.lex.clean Done.'
