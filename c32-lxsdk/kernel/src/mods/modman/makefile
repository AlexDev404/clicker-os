include ../../makefile.$(OSTYPE)

modsources=$(RECODE)modman.c messages.c
module=modman
modcflags = -O3 -fno-builtin
targetdir=$(disk)
moddir=..

modname=ModuleManager
modtarget=0x200000
modtype=kernal --x-auto

moddebug=-dblevel 0
slang-extra=-dblevel 0

include ../makemod.$(OSTYPE)

all: $(targetdir)/$(module).kmd

clean: modclean
	@ $(clean_backup)
