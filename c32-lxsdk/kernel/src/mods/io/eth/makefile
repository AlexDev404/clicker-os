include ../../../makefile.$(OSTYPE)
HIDDEN=.
modsources=$(RECODE)ne2k.c
module=ne2k
modcflags = -O3 -fno-builtin -ffreestanding -I../include
targetdir=$(disk)
moddir=../..

modname=ne2k-driver
modtarget=0x200000
modtype=kernal
drvnfo=drvnfo.bin


all: drvnfo.bin $(targetdir)/$(module).drv

include ../../makemod.$(OSTYPE)

%.bin: %.asm
	nasm -fbin $< -o $@

clean: modclean
	@ $(clean_backup)

