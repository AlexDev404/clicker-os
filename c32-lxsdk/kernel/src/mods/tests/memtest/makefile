include ../../../makefile.$(OSTYPE)

modsources=memtest.c ../../memory.c
module=memtest
modcflags = -O3 -fno-builtin -I../../../core/head/
targetdir=$(disk)
moddir=../..

modname=MemoryTest
modtarget=0x200000
modtype=kernal

slang-extra=-dblevel 0

include ../../makemod.$(OSTYPE)

all: $(targetdir)/$(module).kmd

dis: $(module).mo
	@ objdump -d $(module).mo >$(module).dis
	@ objdump -x $(module).mo >$(module).sym

exports.o: exports.c
	@ $(cc) -c -o $@ $< -D__MODULE_HELPER__ -I ../../../head/ -D__MODULE__

clean: modclean
	@ $(clean_backup)