# make file for header files.
CC=gcc
CFLAGS= -I ../head -I ../head/shared
DEBUG=
LDFLAGS=
BINDIR=../bin
HEADERS=../head/shared/*.h ../head/global.h
OBJECTS=../bin/textfile.o ../bin/storage.o

RM=rm

all: 
	@ echo '* tools.head.all'
clean:
	@ echo '* tools.head.clean'
	@echo '  Cleaning object files ...'
	@ -$(RM) *.o 2>/dev/null
	@ -$(RM) shared/*.o 2>/dev/null
	@echo '  Cleaning backup files...'
	@ -$(RM) *~ 2>/dev/null
	@ -$(RM) shared/*~ 2>/dev/null
	@echo '* tools.head.clean: Done.'
