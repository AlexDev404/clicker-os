moddir=../..
include $(moddir)/../makefile.$(OSTYPE)
cflags:=-g $(cflags)
modsources=$(RECODE)test.c
module=test

targetdir=$(disk)


modname=TestModule
modtarget=0x800000
modtype=kernal --x-hdr INFO info.txt --x-hdr MAKE makefile

include $(moddir)/makemod.$(OSTYPE)

all: $(targetdir)/$(module).kmd

#.exports.c: .exports.dir .exports.pag $(CLICKER)/tools/misc/mkexports.pl
#	@ perl $(CLICKER)/tools/misc/mkexports.pl $(wildcard *.c)

clean: modclean
	@ $(clean_backup)
	@ -$(rm) test.kmd
