include ../../../config.$(OSTYPE)
CC=gcc
CFLAGS=-g -I ../head $(envcflags) -I ../head/shared -I ../data -include rule.h -include sr.h -g
# make file for datafiles.
SEMFLAGS=-I ../head -I../head/shared -I . -include ../head/global.h -g
DEBUG=-g
RUNTIMEDEBUG=-dbmask 0
LDFLAGS=
BINDIR=../bin
HEADERS=*.h
SPECIALHEADERS=../head/*.h ../head/shared/*.h *.h
OBJECTS=../bin/debugram.o ../bin/grammar.o ../bin/rule.o ../bin/sr.o ../bin/

all: $(OBJECTS) # $(BINDIR)/special.o
	@ echo '  * comp.data.all'
	@ cd sem ; $(MAKE) all

test: $(OBJECTS) # $(BINDIR)/special.o
	@ echo '  * comp.data.test'
	@ cd sem ; $(MAKE) test

$(BINDIR)/special.o: special.c $(SPECIALHEADERS)
	@ echo 'HELLO'
	@ $(CC) $(SEMFLAGS) -c -o $@ $<

$(BINDIR)/%.o: %.c $(HEADERS)
	@ echo "    Generating object from $< ..."
	@$(CC) $(CFLAGS) $(DEBUG) -c -o $(BINDIR)/$@ $<



clean:
	@ echo '  * comp.data.clean'
	@echo '    Cleaning object files ...'
	@ -$(RM) *.o $(NOERROR)
	@echo '    Cleaning backup files...'
	@ -$(clean_backup)
	@ cd sem ; $(MAKE) clean
	@echo 'Done.'
