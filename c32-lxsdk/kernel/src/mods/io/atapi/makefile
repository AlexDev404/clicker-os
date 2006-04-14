include ../../../makefile.$(OSTYPE)

modsources=$(RECODE)ide.c
module=idelba
modcflags = -O3 -fno-builtin -ffreestanding -I../include
targetdir=$(disk)
moddir=../..

modname=IDE-LBA
modtarget=0x200000
modtype=kernal
drvnfo=.drvnfo.bin

slang-extra=-dblevel 0

all: $(targetdir)/$(module).drv

include ../../makemod.$(OSTYPE)

clean: modclean
	@ $(clean_backup)

