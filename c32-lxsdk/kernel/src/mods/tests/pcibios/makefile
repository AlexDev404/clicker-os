include ../../../makefile.$(OSTYPE)

modsources=test.c
module=pcibios

targetdir=$(disk)
moddir=../..

modname=PciBiosScanner
modtarget=0x800000
modtype=kernal --x-hdr INFO info.txt --x-hdr MAKE makefile
#-dblevel 15 -dbmask 255

slang-extra=-dblevel 0

include ../../makemod.$(OSTYPE)

all: $(targetdir)/$(module).kmd

clean: modclean
	@ $(clean_backup)
	@ -$(rm) test.kmd
