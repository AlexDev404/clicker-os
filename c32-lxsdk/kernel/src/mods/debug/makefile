include ../../makefile.$(OSTYPE)

HIDDEN=.

modsources=./$(HIDDEN)common.c ./$(HIDDEN)dbpannel.c ./$(HIDDEN)dbkds.c ./$(HIDDEN)dbtbl.c
module=debug
modcflags = -O3 -fno-builtin
targetdir=$(disk)
moddir=..

modname=DebugPannels
modtarget=0x200000
modtype=kernal --x-auto

slang-extra=-dblevel 0

include ../makemod.$(OSTYPE)


all: $(targetdir)/$(module).kmd

$(HIDDEN)%.c: %.c $(CLICKER)/kernel/plugins/*.pl $(CLICKER)/tools/misc/cm.pl
	@ echo "transcoding $<"
	@ perl $(CLICKER)/tools/misc/cm.pl $< out $@

exports.c: .exports.dir .exports.pag $(CLICKER)/tools/misc/mkexports.pl
	@ perl $(CLICKER)/tools/misc/mkexports.pl $(wildcard *.c)


dis: $(module).mo
	@ objdump -d $(module).mo >$(module).dis
	@ objdump -x $(module).mo >$(module).sym

%.e:%.c
	@ $(cc) -E $< -I ../../head/ >$@ -I../../core/head/

%.s:%.c
	@ $(cc) -S $< -I ../../head/ >$@ -I../../core/head/


exports.o: exports.c
	@ $(cc) -c -o $@ $< -D__MODULE_HELPER__ -I ../../head/ -D__MODULE__ \
	  -fno-builtin
exports.s: exports.c
	@ $(cc) -S -o $@ $< -D__MODULE_HELPER__ -I ../../head/ -D__MODULE__

clean: modclean
	@ $(clean_backup)
	-rm $(HIDDEN)*.c $(HIDDEN)*.o $(HIDDEN)*.d $(HIDDEN)exports.*