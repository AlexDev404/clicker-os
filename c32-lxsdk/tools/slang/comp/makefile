include ../../config.$(OSTYPE)
include ../../makefile.$(OSTYPE)
CC=gcc
CFLAGS=-g -I head $(envcflags) -I head/shared -I data/
DEBUG=-g
RUNTIMEDEBUG=-dbmask 0
LDFLAGS=
BINDIR=./bin
HEADERS=head/shared/*.h head/*.h data/*.h 
OBJECTS=./bin/compiler.o ./bin/context.o ./bin/ttree.o ./bin/init.o ./bin/externs.o
outname=slang$(EXE_SUFFIX)

all: $(OBJECTS)
	@ echo '* comp.all'
	@ $(MAKE) -C misc all
	@ $(MAKE) -C data all

test:all ../$(outname)
	@ echo '* comp.test'
../$(outname): $(BINDIR)/*.o $(BINDIR)/shared/*.o

	@ echo linking
	@ $(CC) $(BINDIR)/*.o $(BINDIR)/shared/*.o -o ../$(outname) \
		$(DEBUG) -L $(DJDIR)/lib/ -Xlinker -Map -Xlinker slang.map
#	@ echo 'copying with $(cp)'
#	@ $(cp) $(outname) ..

$(BINDIR)/%.o: %.c $(HEADERS) 
	@ echo "  Generating object from $< ..."
	@$(CC) $(CFLAGS) $(DEBUG) -c -o $@ $<

clean:
	@ echo '* comp.clean'
	@echo '  Cleaning debug files ...'
	@ -$(RM) *.html $(NOERROR)
	@ -$(RM) debug.out $(NOERROR)
	@echo '  Cleaning object files ...'
	@ -$(RM) *.o $(NOERROR)
	@ -$(RM) bin$(DIRSEP)*.o $(NOERROR)
	@ -$(RM) bin$(DIRSEP)shared$(DIRSEP)*.o $(NOERROR)
	@ -$(RM) $(outname) $(NOERROR)
	@echo '  Cleaning backup files...'
	@ -$(CLEANUP)
	@$(MAKE) -C misc clean
	@$(MAKE) -C head clean
	@$(MAKE) -C data clean
	@echo '* comp.clean: Done.'