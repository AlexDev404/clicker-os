include ../../makefile.$(OSTYPE)

modsources=./user.c ./prog.c ./binterpr.c
modothers=
module=user
modcflags = -O3 -fno-builtin
targetdir=$(disk)
moddir=..

modname=userlevel
modtarget=0x200000
modtype=kernal --x-auto

moddebug=-dblevel 0
slang-extra=-dblevel 0

include ../makemod.$(OSTYPE)

all: $(modothers) $(targetdir)/$(module).kmd

%.o: %.asm
	@ $(asm) -f$(objformat) -o $@ $< -i ../../head/asm/

dis: $(module).mo
	@ objdump -d $(module).mo >$(module).dis
	@ objdump -x $(module).mo >$(module).sym

exports.o: exports.c
	@ $(cc) -c -o $@ $< -D__MODULE_HELPER__ -I ../../head/ -D__MODULE__ \
	  -fno-builtin

%.e:%.c
	@ $(cc) -E $< -I ../../head/ >$@ -I../../core/head/
%.s:%.c
	@ $(cc) -S $< -I ../../head/ >$@ -I../../core/head/

exports.s: exports.c
	@ $(cc) -S -o $@ $< -D__MODULE_HELPER__ -I ../../head/ -D__MODULE__

clean: modclean
	@ $(clean_backup)
