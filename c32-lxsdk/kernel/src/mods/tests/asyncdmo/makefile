include ../../../makefile.$(OSTYPE)

HIDDEN=.
modsources=./.async1.c
module=async1
modcflags = -O3 -fno-builtin
targetdir=$(disk)
moddir=../..

modname=AsyncServer
modtarget=0x800000
modtype=system --x-auto

slang-extra=-dblevel 0

include ../../makemod.$(OSTYPE)

all: $(targetdir)/$(module).kmd

dis: $(module).mo
	@ objdump -d $(module).mo >$(module).dis
	@ objdump -x $(module).mo >$(module).sym

exports.c: .exports.dir .exports.pag $(CLICKER)/tools/misc/mkexports.pl
	@ perl $(CLICKER)/tools/misc/mkexports.pl $(wildcard *.c)

clean: modclean
	@ $(clean_backup)