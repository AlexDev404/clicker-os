include ../../makefile.$(OSTYPE)

modsources=$(RECODE)common.c $(RECODE)dbpaging.c
module=pgdebug
modcflags = -O3 -fno-builtin
targetdir=$(disk)
moddir=..

modname=PagingDebugger
modtarget=0x200000
modtype=kernal

slang-extra=-dblevel 0

include ../makemod.$(OSTYPE)

all: $(targetdir)/$(module).kmd

clean: modclean
	@ $(clean_backup)