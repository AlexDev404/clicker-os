include ../../../makefile.$(OSTYPE)
modsources=$(RECODE)bdascan.c
module=biosscan
modcflags = -O3 -fno-builtin -ffreestanding -I../include
targetdir=$(disk)
moddir=../..

modname=bios-scanner
modtarget=0x200000
modtype=kernal
drvnfo=.drvnfo.bin


all: $(targetdir)/$(module).drv

include ../../makemod.$(OSTYPE)

clean: modclean
	@ $(clean_backup)

