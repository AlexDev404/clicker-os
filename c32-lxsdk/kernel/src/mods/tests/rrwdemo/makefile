moddir=../..
include $(moddir)/../makefile.$(OSTYPE)

modsources=$(RECODE)rrwdemo.c
module=rrwdemo
modcflags = -O3 -fno-builtin
targetdir=$(disk)


modname=READ-write-demo
modtarget=0x200000
modtype=kernal --x-auto

slang-extra=-dblevel 0

include $(moddir)/makemod.$(OSTYPE)

all: $(targetdir)/$(module).kmd

dis: $(module).mo
	@ objdump -d $(module).mo >$(module).dis
	@ objdump -x $(module).mo >$(module).sym

clean: modclean
	@ $(clean_backup)