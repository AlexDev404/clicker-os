# make file for miscellaneous shared files.
CC=gcc
CFLAGS= -I ../../head/ -I ../../head/shared/ -I g:/djgpp/include -I ../../data/
DEBUG=
LDFLAGS=
BINDIR=../../bin/shared
OBJECTS=../../bin/shared/avl.o ../../bin/shared/clp.o \
	../../bin/shared/debug.o ../../bin/shared/mem.o


RM=rm

all: $(OBJECTS)

$(BINDIR)/%.o: %.c ../../head/shared/*.h ../../head/global.h #*/
	@ echo "    Generating object from $< ..."
	@$(CC) $(CFLAGS) $(DEBUG) -c -o $(BINDIR)/$@ $<

clean:
	@echo '  * tools.misc.shared.clean'
	@echo '    Cleaning object files ...'
	@ -$(RM) *.o 2>/dev/null
	@echo '    Cleaning backup files...'
	@ -$(RM) *~ 2>/dev/null
	@echo '  * tools.misc.shared.clean: Done.'

