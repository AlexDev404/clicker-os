# make file for compiler.
CC=gcc
CFLAGS= -I head/ -I head/shared/ -I data/
DEBUG=-g
RUNTIMEDEBUG=-dbmask 0
LDFLAGS=
BINDIR=./bin
HEADERS=head/shared/*.h head/*.h data/*.h #*/
OBJECTS=./bin/compiler.o ./bin/context.o ./bin/ttree.o ./bin/init.o ./bin/externs.o
outname=slang
cp = cp

all: $(OBJECTS)
	@ echo '* comp.all'
	@ $(MAKE) -C misc all
	@ $(MAKE) -C data all

test:all
	@ echo '* comp.test'
	@ echo linking
	$(CC) $(BINDIR)/*.o $(BINDIR)/shared/*.o -o $(outname) \
		$(DEBUG) -Xlinker -Map -Xlinker slang.map
	 $(cp) $(outname) ..

$(BINDIR)/%.o: %.c $(HEADERS)
	@ echo "  Generating object from $< ..."
	@$(CC) $(CFLAGS) $(DEBUG) -c -o $@ $<

clean:
	@ echo '* comp.clean'
	@echo '  Cleaning debug files ...'
	@ -$(RM) *.html 2>/dev/null
	@ -$(RM) debug.out 2>/dev/null
	@echo '  Cleaning object files ...'
	@ -$(RM) *.o 2>/dev/null
	@ -$(RM) bin/*.o 2>/dev/null
	@ -$(RM) bin/shared/*.o 2>/dev/null
	@ -$(RM) tryme
	@echo '  Cleaning backup files...'
	@ -$(RM) *~ 2>/dev/null
	@cd misc ; $(MAKE) clean
	@cd head ; $(MAKE) clean
	@cd data ; $(MAKE) clean
	@echo '* comp.clean: Done.'
