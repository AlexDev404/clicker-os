moddir=../..
include $(moddir)/../makefile.$(OSTYPE)

modsources=$(RECODE)async2.c 
module=async2
modcflags = -O3 -fno-builtin
targetdir=$(disk)


modname=AsyncClient
modtarget=0x800000
modtype=system

slang-extra=-dblevel 0

include $(moddir)/makemod.$(OSTYPE)

all: $(targetdir)/$(module).kmd

dis: $(module).mo
	@ objdump -d $(module).mo >$(module).dis
	@ objdump -x $(module).mo >$(module).sym

#exports.o: exports.c
#	@ $(cc) -c -o $@ $< -D__MODULE_HELPER__ -I ../../../head/ -D__MODULE__ \
#	  -fno-builtin
#exports.s: exports.c
#	@ $(cc) -S -o $@ $< -D__MODULE_HELPER__ -I ../../../head/ -D__MODULE__

clean: modclean
	@ $(clean_backup)
