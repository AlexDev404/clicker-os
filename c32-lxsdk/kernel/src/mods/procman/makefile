include ../../makefile.$(OSTYPE)

modsources=$(RECODE)procman.c
module=procman
modcflags = -O3 -fno-builtin -g
targetdir=$(disk)
moddir=..

modname=ProcessManager
modtarget=0x200000
modtype=system --x-mihdr MDEP process

moddebug=-dblevel 0
slang-extra=-dblevel 0

include ../makemod.$(OSTYPE)

all: $(targetdir)/$(module).kmd

dis: $(module).mo
	@ objdump -d $(module).mo >$(module).dis
	@ objdump -x $(module).mo >$(module).sym

exports.o: exports.c
	@ $(cc) -c -o $@ $< -D__MODULE_HELPER__ -I ../../head/ -D__MODULE__ \
	  -fno-builtin
exports.s: exports.c
	@ $(cc) -S -o $@ $< -D__MODULE_HELPER__ -I ../../head/ -D__MODULE__

clean: modclean
	@ $(clean_backup)