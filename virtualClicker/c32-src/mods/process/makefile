include ../../makefile.$(OSTYPE)

modsources=process.c ../threads.c ../memory.c ./proc.c ./resource.c ../hardware.c ./exec.c
modothers=syscall.o
module=process
modcflags = -O3 -fno-builtin
targetdir=$(disk)
moddir=..

modname=C32-process
modtarget=0x200000
modtype=kernal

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
exports.s: exports.c
	@ $(cc) -S -o $@ $< -D__MODULE_HELPER__ -I ../../head/ -D__MODULE__

clean: modclean
	@ $(clean_backup)
