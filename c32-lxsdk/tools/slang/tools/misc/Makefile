# make file for miscellaneous tools files.
CC=gcc
CFLAGS= -I ../head -I ../head/shared
DEBUG=
LDFLAGS=
BINDIR=../bin
HEADERS=../head/shared/*.h ../head/global.h
OBJECTS=../bin/textfile.o ../bin/storage.o

RM=rm

all: $(OBJECTS)
	@ echo '* tools.miscellaneous.all'
	@ echo '  Generating shared files ...'
	@ cd shared ; $(MAKE) all

$(BINDIR)/%.o: %.c $(HEADERS)
	@ echo "  Generating object from $< ..."
	@$(CC) $(CFLAGS) $(DEBUG) -c -o $(BINDIR)/$@ $<

clean:
	@echo '* tools.miscellaneous.clean'
	@echo '  Cleaning object files ...'
	@ -$(RM) *.o 2>/dev/null
	@echo '  Cleaning backup files...'
	@ -$(RM) *~ 2>/dev/null
	@cd shared ; $(MAKE) clean
	@echo '* tools.miscellaneous: Done.'