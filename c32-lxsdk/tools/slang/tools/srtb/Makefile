# make file for sr table generator files.
CC=gcc
CFLAGS= -I ../head -I ../head/shared
DEBUG=
LDFLAGS=
BINDIR=../bin
HEADERS=../head/shared/*.h ../head/global.h
OBJECTS=../bin/init.o ../bin/names.o ../bin/rulez.o \
	../bin/srtbuild.o ../bin/sub.o

RM=rm

all: $(OBJECTS)
	@ echo '* tools.srtb.all'

$(BINDIR)/%.o: %.c $(HEADERS)
	@ echo "  Generating object from $< ..."
	@$(CC) $(CFLAGS) $(DEBUG) -c -o $(BINDIR)/$@ $<

clean:
	@ echo '* tools.srtb.clean'
	@ echo '  Cleaning object files ...'
	@ -$(RM) *.o 2>/dev/null
	@ echo '  Cleaning backup files...'
	@ -$(RM) *~ 2>/dev/null
	@ echo '* tools.srtb.clean: Done.'