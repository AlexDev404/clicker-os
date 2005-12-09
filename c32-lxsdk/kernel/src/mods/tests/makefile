include ../../makefile.$(OSTYPE)

# make file for the whole GuIDL project
# CC=gcc
# RM=del
UNUSED_SUBDIRS=syscow pcibios asyncdmo semdemo rrwdemo wrwdemo 
SUBDIRS=test user syscall testio testp2 streams
# alltogether, there's 384K of modules, and that's more than our loader can handle.

# testp2 user  syscall testio memtest newsched asyncdmo asyncdmc kds2
IDLfiles=./hello.idl
APIfiles=$(subst .idl,.api,$(subst ./,$(srcpath)/src/head/api/,$(IDLfiles)))


# re-build every module
all: api
	@ $(makeall)
	@ echo 'all modules made'

api: $(APIfiles)
	@ echo $(APIfiles)

$(srcpath)/src/head/api/%.api: %.idl
	@ perl $(toolpath)/misc/tidy.pl $@ $< 


%.o: %.c ../head/*
	@ echo 'src/mods : compiling $< ... '
	@ $(cc) $< -c -I ../head/ -O2


clean:
	@ echo 'cleaning...'
	@ -$(rm) *.o
#	@ $(clean_backup)
	$(cleanall)
