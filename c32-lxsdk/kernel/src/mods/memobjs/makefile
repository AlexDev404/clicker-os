include ../../makefile.$(OSTYPE)

modsources=$(RECODE)common.c $(RECODE)stack.c $(RECODE)systack.c
module=memobjs
modcflags = -O3 -fno-builtin -fstrict-aliasing
targetdir=$(disk)
moddir=..

modname=CoreMemObjects
modtarget=0x200000
modtype=kernal --x-auto

slang-extra=-dblevel 0

include ../makemod.$(OSTYPE)

all: $(targetdir)/$(module).kmd

dis: $(module).mo
	@ objdump -d $(module).mo >$(module).dis
	@ objdump -x $(module).mo >$(module).sym

%.e: %.c
	@ $(cc) -E $< -I ../../head/ -I ../../core/head >$@

exports.o: exports.c
	@ $(cc) -c -o $@ $< -D__MODULE_HELPER__ -I ../../head/ -D__MODULE__ \
	  -fno-builtin
exports.s: exports.c
	@ $(cc) -S -o $@ $< -D__MODULE_HELPER__ -I ../../head/ -D__MODULE__

clean: modclean
	@ $(clean_backup)
	@ -$(rm) memobjs.kmd
