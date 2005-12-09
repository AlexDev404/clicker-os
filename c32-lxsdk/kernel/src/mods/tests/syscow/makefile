include ../../../makefile.$(OSTYPE)

modsources=$(RECODE)test.c
module=cowtest

targetdir=$(disk)
moddir=../..

modname=TestModule
modtarget=0x800000
modtype=kernal --x-ihdr WARN "This module intentionnally performs ope-ration that will trigger a page fault onprocessors that support CR0.PW. The module loader thread has been switched to de-bug mode. Switch to debug console and press space to execute the test step by  step."
#-dblevel 15 -dbmask 255

slang-extra=-dblevel 0

include ../../makemod.$(OSTYPE)

all: $(targetdir)/$(module).kmd

clean: modclean
	@ $(clean_backup)
	@ -$(rm) test.kmd
