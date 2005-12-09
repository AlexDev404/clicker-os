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
drvnfo=.drvnfo.bin


all: $(targetdir)/$(module).drv

include ../../makemod.$(OSTYPE)

clean: modclean
	@ $(clean_backup)

