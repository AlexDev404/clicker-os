include ../../makefile.$(OSTYPE)

HIDDEN=.

modsources=./$(HIDDEN)user.c ./$(HIDDEN)prog.c ./$(HIDDEN)binterpr.c
modothers=
module=user
modcflags = -O3 -fno-builtin $(C32TARGET)
targetdir=$(disk)
moddir=..

modname=userlevel
modtarget=0x200000
modtype=kernal --x-auto --x-mihdr MDEP process

moddebug=-dblevel 0
slang-extra=-dblevel 0

include ../makemod.$(OSTYPE)

all: $(modothers) $(targetdir)/$(module).kmd

$(HIDDEN)%.c: %.c $(CLICKER)/kernel/plugins/*.pl $(CLICKER)/tools/misc/cm.pl
	@ echo "transcoding $<"
	@ perl $(CLICKER)/tools/misc/cm.pl $< out $@

exports.c: .exports.dir .exports.pag $(CLICKER)/tools/misc/mkexports.pl
	@ perl $(CLICKER)/tools/misc/mkexports.pl $(wildcard *.c)

%.o: %.asm
	@ $(asm) -f$(objformat) -o $@ $< -i ../../head/asm/

dis: $(module).mo
	@ objdump -d $(module).mo >$(module).dis
	@ objdump -x $(module).mo >$(module).sym

exports.o: exports.c
	@ $(cc) -c -o $@ $< -D__MODULE_HELPER__ -I ../../head/ -D__MODULE__ \
	  -fno-builtin
%.s:%.c
	@ $(cc) -S $< -I ../../head/ >$@ -I../../core/head/

%.e:%.c
	@ $(cc) -E $< -I ../../head/ >$@ -I../../core/head/

exports.s: exports.c
	@ $(cc) -S -o $@ $< -D__MODULE_HELPER__ -I ../../head/ -D__MODULE__

clean: modclean
	@ $(clean_backup)
