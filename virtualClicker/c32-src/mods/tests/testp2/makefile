include ../../../makefile.$(OSTYPE)

modsources=testp2.c ../../memory.c ../../shwr.c ../../threads.c ../../process.c
module=testp2
modcflags = -O3 -fno-builtin
targetdir=$(disk)
moddir=../..

modname=PAGER-II-test
modtarget=0x200000
modtype=system

#slang-extra=-dblevel 5 -dbnokey -dbfile slang.err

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
	@ -$(rm) memobjs.kmd