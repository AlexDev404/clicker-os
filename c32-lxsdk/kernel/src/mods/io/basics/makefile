include ../../../makefile.$(OSTYPE)

modsources=$(RECODE)timer.c

module=iobasics
modcflags = -O3 -fno-builtin -ffreestanding -I ../include
targetdir=$(disk)
moddir=../..

modname=IO-basics
modtarget=0x200000
modtype=kernal
drvnfo=.drvnfo.bin

all: $(targetdir)/$(module).drv

include ../../makemod.$(OSTYPE)

clean: modclean
	@ $(clean_backup)

