include ../../../makefile.$(OSTYPE)

HIDDEN=.

modsources=./$(HIDDEN)timer.c

module=iobasics
modcflags = -O3 -fno-builtin -ffreestanding -I ../include
targetdir=$(disk)
moddir=../..

modname=IO-basics
modtarget=0x200000
modtype=kernal
drvnfo=drvnfo.bin

slang-extra=-dblevel 0

all: drvnfo.bin $(targetdir)/$(module).drv

include ../../makemod.$(OSTYPE)


$(HIDDEN)%.c: %.c $(CLICKER)/kernel/plugins/*.pl $(CLICKER)/tools/misc/cm.pl
	@ echo "transcoding $<"
	@ perl $(CLICKER)/tools/misc/cm.pl $< out $@

exports.c: .exports.dir .exports.pag $(CLICKER)/tools/misc/mkexports.pl
	@ perl $(CLICKER)/tools/misc/mkexports.pl $(wildcard *.c)

%.bin: %.asm
	nasm -fbin $< -o $@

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

