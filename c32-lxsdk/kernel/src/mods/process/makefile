include ../../makefile.$(OSTYPE)

modsources=process.c ./proc.c ./resource.c ./exec.c
modothers=syscall.o
module=process
modcflags = -O3 -fno-builtin
targetdir=$(disk)
moddir=..

modname=C32-process
modtarget=0x200000
modtype=kernal --x-auto --x-dos

moddebug=-dblevel 15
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
	@ perl $(toolpath)/misc/mkapi.pl process exports.c >$(srcpath)/src/head/api/process.api
%.s: %.c
	@ $(cc) -S -o $@ $< -I ../../core/head/ -I ../../head/ -O3
%.e: %.c
	@ $(cc) -E $< -I ../../head/ -I ../../core/head >$@

clean: modclean
	@ $(clean_backup)
