include ../../../makefile.$(OSTYPE)

CFLAGS=-g 
modsources=$(RECODE)atascan.c $(RECODE)atakds.c $(RECODE)atacore.c $(RECODE)ataqueue.c
module=ata
modcflags = -O3 -fno-builtin -ffreestanding -I ../include $(C32TARGET)
targetdir=$(disk)
moddir=../..

modname=ATA-bus
modtarget=0x200000
modtype=kernal
drvnfo=.drvnfo.bin

slang-extra=-dblevel 0

all: $(targetdir)/$(module).drv $(apipath)/atacore.sym

include ../../makemod.$(OSTYPE)

clean: modclean
	@ $(clean_backup)

