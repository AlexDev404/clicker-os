include ../../../makefile.$(OSTYPE)

modsources=$(RECODE)ioman.c $(RECODE)broker.c $(RECODE)poltbl.c $(RECODE)buffer.c
module=ioman
modcflags = -O3 -fno-builtin -I ../include $(C32TARGET) -g
targetdir=$(disk)
moddir=../..

modname=IO-manager
modtarget=0x200000
modtype=kernal --x-auto --x-mihdr MDEP pager2

slang-extra=-dblevel 0

include ../../makemod.$(OSTYPE)

all: $(targetdir)/$(module).kmd



clean: modclean
	@ $(clean_backup)