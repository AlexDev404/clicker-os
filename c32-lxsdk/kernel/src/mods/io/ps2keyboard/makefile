include ../../../makefile.$(OSTYPE)
HIDDEN=.
modsources=$(RECODE)ps2keyboard.c
module=ps2keyboard
modcflags = -O3 -fno-builtin -ffreestanding -I../include
targetdir=$(disk)
moddir=../..

modname=ps2keyboard-driver
modtarget=0x200000
modtype=kernal
drvnfo=.drvnfo.bin


all: $(targetdir)/$(module).drv

include ../../makemod.$(OSTYPE)

clean: modclean
	@ $(clean_backup)

