moddir=../..
include $(moddir)/../makefile.$(OSTYPE)

modsources=$(RECODE)test.c
module=pcibios

targetdir=$(disk)


modname=PciBiosScanner
modtarget=0x800000
modtype=kernal --x-hdr INFO info.txt --x-hdr MAKE makefile


slang-extra=-dblevel 0

include $(moddir)/makemod.$(OSTYPE)

all: $(targetdir)/$(module).kmd

clean: modclean
	@ $(clean_backup)
	@ -$(rm) test.kmd
