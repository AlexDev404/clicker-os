moddir=../..
include $(moddir)/../makefile.$(OSTYPE)

modsources=$(RECODE)wrwdemo.c
module=wrwdemo
modcflags = -O3 -fno-builtin
targetdir=$(disk)

modname=read-WRITE-demo
modtarget=0x200000
modtype=kernal

slang-extra=-dblevel 0

include $(moddir)/makemod.$(OSTYPE)

all: $(targetdir)/$(module).kmd


clean: modclean
	@ $(clean_backup)