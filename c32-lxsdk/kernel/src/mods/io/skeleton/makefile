include ../../../makefile.$(OSTYPE)
HIDDEN=.
modsources=./$(HIDDEN)driver.c
module=skeldrv
modcflags = -O3 -fno-builtin -ffreestanding -I../include
targetdir=$(disk)
moddir=../..

modname=skeleton-driver
modtarget=0x200000
modtype=kernal -dblevel 15 -dbmask 255
drvnfo=drvnfo.bin


all: drvnfo.bin $(targetdir)/$(module).drv

include ../../makemod.$(OSTYPE)

%.bin: %.asm
	nasm -fbin $< -o $@

dis: $(module).mo
	@ objdump -d $(module).mo >$(module).dis
	@ objdump -x $(module).mo >$(module).sym

exports.c: .exports.dir .exports.pag $(CLICKER)/tools/misc/mkexports.pl
	@ perl $(CLICKER)/tools/misc/mkexports.pl $(wildcard *.c)

exports.o: exports.c
	@ $(cc) -c -o $@ $< -D__MODULE_HELPER__ -I ../../../head/ -D__MODULE__ \
	  -fno-builtin
exports.s: exports.c
	@ $(cc) -S -o $@ $< -D__MODULE_HELPER__ -I ../../../head/ -D__MODULE__

clean: modclean
	@ $(clean_backup)

