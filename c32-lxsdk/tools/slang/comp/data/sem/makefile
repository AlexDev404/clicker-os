# make file for datafiles.
CC=gcc
CFLAGS=-include rule.h -include sr.h -g
SEMFLAGS=-I ../../head/ -I../../head/shared/ -I ../ -I g:/djgpp/include\
	    -include ../../head/global.h -g -include ../../head/externs.h
DEBUG=-g
RUNTIMEDEBUG=-dbmask 0
LDFLAGS=
BINDIR=../../bin
HEADERS=../../head/*.h ../../head/shared/*.h ../*.h
OBJECTS=../../bin/all.o
TESTOBJS=../../bin/demo.o

RM=rm

all: $(OBJECTS)
	@ echo '    * comp.data.sem.all'

test: $(TESTOBJS)
	@ echo '    * comp.data.sem.test'

$(BINDIR)/%.o: %.c $(HEADERS)
	@ echo "    Generating object from $< ..."
	@$(CC) $(SEMFLAGS) $(DEBUG) -c -o $@ $<

clean:
	@ echo '  * comp.data.clean'
	@echo '    Cleaning object files ...'
	@ -$(RM) *.o 2>/dev/null
	@echo '    Cleaning backup files...'
	@ -$(RM) *~ 2>/dev/null
	@echo 'Done.'
