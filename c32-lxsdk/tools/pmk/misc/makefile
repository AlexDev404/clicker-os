include ../../config.$(OSTYPE)
# make file for miscellaneous shared files.
CC=gcc
CFLAGS= -I ../head/ $(envcflags) -I $(srcpath)/src/head
DEBUG=-g
LDFLAGS=
BINDIR=../bin
OBJECTS=$(BINDIR)/clp.o $(BINDIR)/debug.o

all: $(OBJECTS)

$(BINDIR)/%.o: %.c ../head/*.h 
	@ echo "    Generating object from $< ..."
	@$(CC) $(CFLAGS) $(DEBUG) -c -o $(BINDIR)/$@ $<

clean:
	@echo '  * tools.misc.shared.clean'
	@echo '    Cleaning object files ...'
	@ -$(RM) *.o $(NOERROR)
	@echo '    Cleaning backup files...'
	@ -$(CLEANUP) $(NOERROR)
	@echo '  * tools.misc.shared.clean: Done.'

