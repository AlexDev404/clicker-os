include $(CLICKER)/tools/config.$(OSTYPE)
# make file for miscellaneous shared files.
CFLAGS= -I ../head/ -Ig:/djgpp/include/
DEBUG=-g
LDFLAGS=
BINDIR=../bin
OBJECTS=$(BINDIR)/avl.o $(BINDIR)/clp.o $(BINDIR)/debug.o $(BINDIR)/mem.o
#../bin/avl.o ../bin/clp.o ../bin/debug.o ../bin/mem.o


all: $(OBJECTS)

$(BINDIR)/%.o: %.c ../head/*.h 
	@ echo "    Generating object from $< ..."
	@$(cc) $(CFLAGS) $(DEBUG) -c -o $(BINDIR)/$@ $<

clean:
	@echo '  * tools.misc.shared.clean'
	@echo '    Cleaning object files ...'
	@ -$(RM) *.o $(NOERROR)
	@echo '    Cleaning backup files...'
	@ -$(CLEANUP) $(NOERROR)
	@echo '  * tools.misc.shared.clean: Done.'

