moddir=../..
include $(moddir)/../makefile.$(OSTYPE)

modsources=$(RECODE)testio.c
module=testio
modcflags = -O3 -fno-builtin -I $(moddir)/io/include
targetdir=$(disk)


modname=IO-subsystem-tester
modtarget=0x200000
modtype=system --x-auto --x-mihdr MDEP ioman
#slang-extra=-dblevel 5

all: $(targetdir)/$(module).kmd

include $(moddir)/makemod.$(OSTYPE)

dis: $(module).mo
	@ objdump -d $(module).mo >$(module).dis
	@ objdump -x $(module).mo >$(module).sym

clean: modclean
	@ $(clean_backup)
