include ../../../makefile.$(OSTYPE)
modsources=test.c
module=kds2
modcflags = -O3 -fno-builtin
targetdir=$(disk)
moddir=../..
modothers=namespce.o
modname=KDS2-tester
modtarget=0x200000
modtype=kernal --x-auto
#-dblevel 15 -dbmask 255
#slang-extra=-dblevel 0

%.o: %.cpp
	@echo compiling C++ $<
	@gcc -c $< $(CFLAGS) -I$(moddir)/../head/ -O3
include ../../makemod.$(OSTYPE)

all: $(targetdir)/$(module).kmd

dis: $(module).mo
	@ objdump -d $(module).mo >$(module).dis
	@ objdump -x $(module).mo >$(module).sym

exports.o: exports.c
	@ $(cc) -c -o $@ $< -D__MODULE_HELPER__ -I ../../../head/ -D__MODULE__ \
	  -fno-builtin
exports.s: exports.c
	@ $(cc) -S -o $@ $< -D__MODULE_HELPER__ -I ../../../head/ -D__MODULE__

clean: modclean
	@ $(clean_backup)
