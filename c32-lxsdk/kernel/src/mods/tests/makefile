include ../../makefile.$(OSTYPE)

# make file for the whole GuIDL project
# CC=gcc
# RM=del
SUBDIRS=test semdemo rrwdemo wrwdemo syscow pcibios user syscall asyncdmo
# testio testp2 : those need an IDL of their services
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
