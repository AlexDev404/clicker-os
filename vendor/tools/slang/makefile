# make file for the whole GuIDL project
CC=gcc
RM=del
TAR=pkzip
TARFLAGS=-P -R
GZIP=gzip
GZIPFLAGS=-9
DIRNAME=new

# making the whole project
all:
	@ echo 'Building compiler ...'
	@ $(MAKE) -C comp test




# just rebuild tools
tools:
	@ echo 'Building tools ...'
	@ cd tools ; $(MAKE) tools
#	@ cd lex ; $(MAKE) tools	


# make the test-compiler.
module: test.kmd

# option de link:
#  -T module.ld 	exploiter le fichier de script
#  -n			empˆcher l'alignement par page
#  -r			garder les informations de relogement
#  -Map	$<.map		pour le debug ;)
#  -d			allouer de l'espace pour les symboles COMMON
test.kmd: exports.o print.o test.o module.ld makefile
	@ echo 'linking...'
	@ ld -T module.ld -o test.kmd -n test.o print.o -r -Map test.map -d

exports.c: test.c slang.exe
	@ echo 'slang converting'
	@ slang -i test.c -o exports.c -m
	

%.o: %.c /C32nasm/src/head/*
	@ echo 'compiling $< ... '
	@ gcc $< -c -I /C32nasm/src/head/


clean:
	@ echo 'cleaning compiler'
	@ $(MAKE) -C comp clean
	@ -$(RM) *~ 2>/dev/null

tarball:
	@ echo 'Making archive ...'
	@ date
	@ cd .. ;\
	$(TAR) $(TARFLAGS) slang.zip *.*
	@ echo 'Tarball Done !'

