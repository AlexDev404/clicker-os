include ../../../../config.$(OSTYPE)
CC=gcc
CFLAGS=-g -I ../head $(envcflags) -I ../head/shared -I ../data

# make file for miscellaneous shared files.
CC=gcc
CFLAGS= -I ../../head/ -I ../../head/shared/ -I $(DJDIR)/include -I ../../data/
DEBUG=
LDFLAGS=
BINDIR=../../bin/shared
OBJECTS=../../bin/shared/avl.o ../../bin/shared/clp.o \
	../../bin/shared/debug.o ../../bin/shared/mem.o

all: $(OBJECTS)

$(BINDIR)/%.o: %.c ../../head/shared/*.h ../../head/global.h #*/
	@ echo "    Generating object from $< ..."
	@$(CC) $(CFLAGS) $(DEBUG) -c -o $(BINDIR)/$@ $<

clean:
	@echo '  * tools.misc.shared.clean'
	@echo '    Cleaning object files ...'
	 - $(RM) *.o $(NOERROR)
	@echo '    Cleaning backup files...'
	 - $(clean_backup)
	@echo '  * tools.misc.shared.clean: Done.'

