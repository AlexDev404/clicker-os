include ../../config.$(OSTYPE)
# make file for miscellaneous shared files.
CC=gcc
CFLAGS= -I ../head/ $(envcflags) -I $(srcpath)/src/head
DEBUG=-g
LDFLAGS=
BINDIR=../bin
OBJECTS=$(BINDIR)/clp.o $(BINDIR)/debug.o



RM=rm

all: $(OBJECTS)

$(BINDIR)/%.o: %.c ../head/*.h 
	@ echo "    Generating object from $< ..."
	@$(CC) $(CFLAGS) $(DEBUG) -c -o $(BINDIR)/$@ $<

clean:
	@echo '  * tools.misc.shared.clean'
	@echo '    Cleaning object files ...'
	@ -$(RM) *.o 2>/dev/null
	@echo '    Cleaning backup files...'
	@ -$(RM) *~ 2>/dev/null
	@echo '  * tools.misc.shared.clean: Done.'

