# make file for compiler misc.
CC=gcc
CFLAGS= -I ../head -I ../head/shared -I ../data -Ig:/djgpp/include
DEBUG=-g
RUNTIMEDEBUG=-dbmask 0
LDFLAGS=
BINDIR=../bin
HEADERS=../head/shared/*.h ../head/*.h
OBJECTS=../bin/stack.o ../bin/lex.o ../bin/input.o \
	../bin/t2html.o ../bin/semtools.o ../bin/tank.o

RM=rm

all: $(OBJECTS)
	@ echo '  * comp.misc.all'
	@ cd shared; $(MAKE) all

$(BINDIR)/%.o: %.c $(HEADERS) 
	@ echo "    Generating object from $< ..."
	@$(CC) $(CFLAGS) $(DEBUG) -c -o $(BINDIR)/$@ $<

../bin/locator.o: locator.c $(HEADERS)
	@ echo "    Generating library"
	@$(CC) `gtk-config --cflags` locator.c -c -o ../bin/locator.o
# `gtk-config --libs`
clean:
	@ echo '  * comp.misc.clean'
	@echo '    Cleaning object files ...'
	@ -$(RM) *.o 2>/dev/null
	@echo '    Cleaning backup files...'
	@ -$(RM) *~ 2>/dev/null
	@cd shared ; $(MAKE) clean
	@echo '  * comp.misc.clean: Done.'