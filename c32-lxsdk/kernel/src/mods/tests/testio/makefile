include ../../../makefile.$(OSTYPE)

modsources=testio.c
module=testio
modcflags = -O3 -fno-builtin -I ../../io/include
targetdir=$(disk)
moddir=../..

modname=IO-subsystem-tester
modtarget=0x200000
modtype=system --x-auto
#slang-extra=-dblevel 5

all: $(targetdir)/$(module).kmd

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
