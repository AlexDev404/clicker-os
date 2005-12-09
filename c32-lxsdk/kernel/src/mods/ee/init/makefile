include ../../../makefile.$(OSTYPE)

modsources=./eeinit.c
module=eeinit
modcflags = -O3 -fno-builtin -ffreestanding -I../include
targetdir=$(disk)
moddir=../..

modname=EE-initializator
modtarget=0x200000
modtype=kernal
kextfiles=depends.bin
kextoptions=--x-mhdr MDEP depends.bin

slang-extra=-dblevel 0

all: depends.bin $(targetdir)/$(module).kmd

include ../../makemod.$(OSTYPE)

%.bin: %.asm
	nasm -fbin $< -o $@

%.e: %.c
	$(cc) -E $< -I ../../../head -I ../../../core/head >$@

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

