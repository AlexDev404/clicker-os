include ../../makefile.$(OSTYPE)
# remember not to use ../process.c because its interfaces are defined here :)
modsources=$(RECODE)pager2.c $(RECODE)pfviewer.c $(RECODE)pgcount.c $(RECODE)space.c
# pgclustr.c
module=pager2
modcflags = -O3 -fno-builtin
targetdir=$(disk)
moddir=..

modname=PAGER-II
modtarget=0x200000
modtype=kernal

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