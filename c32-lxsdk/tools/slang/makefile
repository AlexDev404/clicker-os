include ../config.$(OSTYPE)
include ../makefile.$(OSTYPE)
# tools/slang/
CC=gcc
CFLAGS=-g -I head $(envcflags) -I $(srcpath)/src/head

# make file for the whole GuIDL project

# making the whole project
all:
	@ echo 'Building compiler ...'
	@ $(MAKE) -C comp all
	@ $(MAKE) -C comp test

syntax:
	@ $(MAKE) -C tools all
	@ $(MAKE) -C tools data



# just rebuild tools
tools:
	@ echo 'Building tools ...'
	@ cd tools ; $(MAKE) tools
#	@ cd lex ; $(MAKE) tools	


# make the test-compiler.
module: test.kmd

# option de link:
#  -T module.ld 	use a script file 
#  -n			do *not* align on page size
#  -r			keep relocating informations
#  -Map	$<.map		smarter for debugging
#  -d			allocate space for COMMON symbols
test.kmd: exports.o print.o test.o module.ld makefile
	@ echo 'linking...'
	@ ld -T module.ld -o test.kmd -n test.o print.o -r -Map test.map -d

exports.c: test.c slang$(EXE_SUFFIX)
	@ echo 'slang converting'
	@ slang -i test.c -o exports.c -m	

%.o: %.c $(srcpath)/src/head/*
	@ echo 'compiling $< ... '
	@ gcc $< -c -I $(srcpath)/src/head


clean:
	@ echo 'cleaning compiler'
	@ $(MAKE) -C comp clean
	@ -$(CLEANUP) $(NOERROR)
	@ -$(RM) slang$(EXE_SUFFIX) $(NOERROR)

cleaner: clean
	@ $(MAKE) -C tools clean

tarball:
	@ echo 'Making archive ...'
	@ date
	@ cd .. ;\
	$(TAR) $(TARFLAGS) slang.zip *.*
	@ echo 'Tarball Done !'

