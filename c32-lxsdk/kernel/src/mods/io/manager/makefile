include ../../../makefile.$(OSTYPE)

modsources=./ioman.c ./arrays.c
module=ioman
modcflags = -O3 -fno-builtin
targetdir=$(disk)
moddir=../..

modname=IO-manager
modtarget=0x200000
modtype=kernal --x-auto -dblevel 15

#slang-extra=-dblevel 0
slang-extra=-dbfile debug.out

include ../../makemod.$(OSTYPE)

all: $(targetdir)/$(module).kmd

dis: $(module).mo
	@ objdump -d $(module).mo >$(module).dis
	@ objdump -x $(module).mo >$(module).sym

exports.o: exports.c
	@ $(cc) -c -o $@ $< -D__MODULE_HELPER__ -I ../../../head/ -D__MODULE__ \
	  -fno-builtin
exports.s: exports.c
	@ $(cc) -S -o $@ $< -D__MODULE_HELPER__ -I ../../../head/ -D__MODULE__

clean: modclean
	@ $(clean_backup)