include ../../makefile.$(OSTYPE)

# make file for the whole GuIDL project
# CC=gcc
# RM=del
SUBDIRS=test semdemo rrwdemo wrwdemo syscow pcibios testp2 testio user syscall
# testp2 user  syscall testio memtest newsched asyncdmo asyncdmc kds2



# re-build every module
all: 
	@ $(makeall)
	@ echo 'all modules made'

%.o: %.c ../head/*
	@ echo 'src/mods : compiling $< ... '
	@ $(cc) $< -c -I ../head/ -O2


clean:
	@ echo 'cleaning...'
	@ -$(rm) *.o
#	@ $(clean_backup)
	$(cleanall)
