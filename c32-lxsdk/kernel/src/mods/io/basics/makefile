include ../../../makefile.$(OSTYPE)

modsources=./timer.c
module=iobasics
modcflags = -O3 -fno-builtin -ffreestanding
targetdir=$(disk)
moddir=../..

modname=IO-basics
modtarget=0x200000
modtype=kernal --x-auto 

slang-extra=-dblevel 0

api: $(srcpath)/src/head/api/iobasics.api

all:  $(targetdir)/$(module).kmd

include ../../makemod.$(OSTYPE)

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

$(srcpath)/src/head/api/iobasics.api: iobasics.idl
	@ perl $(toolpath)/misc/tidy.pl $< >$@
