include ../../makefile.$(OSTYPE)

# make file for the whole GuIDL project
# CC=gcc
# RM=del
SUBDIRS=memtest test semdemo rrwdemo wrwdemo newsched asyncdmo asyncdmc\
testp2 user kds2 syscall testio


# re-build every module
all: 
	@ $(makeall)
	@ echo 'all modules made'

%.o: %.c ../head/*
	@ echo 'src/mods : compiling $< ... '
	@ gcc $< -c -I ../head/ -O2


clean:
	@ echo 'cleaning...'
	@ -$(rm) *.o
#	@ $(clean_backup)
	$(cleanall)
