include ../../makefile.$(OSTYPE)

# make file for the whole GuIDL project
# CC=gcc
# RM=del
SUBDIRS=manager basics
IDLFILES=iobasics.idl iobroker.idl

# re-build every module
all: api
	@ $(makeall)
	@ echo 'all modules made'


api: $(srcpath)/src/head/api/iobasics.api


%.o: %.c ../head/*
	@ echo 'src/mods : compiling $< ... '
	@ gcc $< -c -I ../head/ -O2


clean:
	@ echo 'cleaning...'
	@ -$(rm) *.o
#	@ $(clean_backup)
	$(cleanall)

$(srcpath)/src/head/api/%.api: %.idl
	@ perl $(toolpath)/misc/tidy.pl $< >$@
