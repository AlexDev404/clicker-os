include ../../makefile.$(OSTYPE)

modsources=$(RECODE)common.c $(RECODE)dbpannel.c $(RECODE)dbkds.c $(RECODE)dbtbl.c
module=debug
modcflags = -O3 -fno-builtin -g
targetdir=$(disk)
moddir=..

modname=DebugPannels
modtarget=0x200000
modtype=kernal --x-auto

slang-extra=-dblevel 0

include ../makemod.$(OSTYPE)


all: $(targetdir)/$(module).kmd

clean: modclean
	@ $(clean_backup)
