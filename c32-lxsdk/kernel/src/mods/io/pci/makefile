include ../../../makefile.$(OSTYPE)

RECODE=.
CFLAGS=-g 
modsources=$(RECODE)pciscan.c $(RECODE)pcicore.c $(RECODE)pcikds.c
module=pci
modcflags = -O3 -fno-builtin -ffreestanding -I ../include $(C32TARGET)
targetdir=$(disk)
moddir=../..

modname=PCI-bus
modtarget=0x200000
modtype=kernal
drvnfo=.drvnfo.bin

slang-extra=-dblevel 0

all: $(targetdir)/$(module).drv $(apipath)/atacore.sym

include ../../makemod.$(OSTYPE)

clean: modclean
	@ $(clean_backup)

