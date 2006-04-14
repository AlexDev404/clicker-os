include ../../../makefile.$(OSTYPE)

modsources=$(RECODE)atapi.c
module=atapi
modcflags = -O3 -fno-builtin -ffreestanding -I../include
targetdir=$(disk)
moddir=../..

modname=ATAPI
modtarget=0x200000
modtype=kernal
drvnfo=.drvnfo.bin

slang-extra=-dblevel 0

all: $(targetdir)/$(module).drv

include ../../makemod.$(OSTYPE)

clean: modclean
	@ $(clean_backup)

