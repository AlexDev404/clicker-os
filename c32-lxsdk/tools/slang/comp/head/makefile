include ../../../config.$(OSTYPE)
CC=gcc
CFLAGS=-g -I ../head $(envcflags) -I ../head/shared

# make file for header files.
DEBUG=
LDFLAGS=
BINDIR=../bin
HEADERS=../head/shared/*.h ../head/global.h
OBJECTS=../bin/textfile.o ../bin/storage.o

all: 

clean:
	@ echo '  * comp.head.clean'
	@echo '    Cleaning object files ...'
	@ -$(RM) *.o $(NOERROR)
	@ -$(RM) shared$(DIRSEP)*.o $(NOERROR)
	@echo '    Cleaning backup files...'
	 -$(CLEANUP) $(NOERROR)
	 -cd shared ; $(CLEANUP) $(NOERROR)
	@echo '  * comp.head.clean: Done.'
