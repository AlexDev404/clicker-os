include ../../../makefile.$(OSTYPE)

modsources=$(RECODE)timer.c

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

%.bin: %.asm
	nasm -fbin $< -o $@


clean: modclean
	@ $(clean_backup)

