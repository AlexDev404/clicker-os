include ../../../makefile.$(OSTYPE)

modsources=test.c
module=test

targetdir=$(disk)
moddir=../..

modname=TestModule
modtarget=0x800000
modtype=kernal

slang-extra=-dblevel 0

include ../../makemod.$(OSTYPE)

all: $(targetdir)/$(module).kmd

clean: modclean
	@ $(clean_backup)
	@ -$(rm) test.kmd
