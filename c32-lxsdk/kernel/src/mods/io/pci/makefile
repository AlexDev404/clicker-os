include ../../../makefile.$(OSTYPE)

RECODE=.
CFLAGS=-g 
modsources=./$(RECODE)pciscan.c ./$(RECODE)pcicore.c ./$(RECODE)pcikds.c
module=pci
modcflags = -O3 -fno-builtin -ffreestanding -I ../include $(C32TARGET)
targetdir=$(disk)
moddir=../..

modname=PCI-bus
modtarget=0x200000
modtype=kernal
drvnfo=drvnfo.bin

slang-extra=-dblevel 0

all: drvnfo.bin $(targetdir)/$(module).drv $(apipath)/atacore.sym

include ../../makemod.$(OSTYPE)

%.bin: %.asm
	nasm -fbin $< -o $@

dis: $(module).mo
	@ objdump -d $(module).mo >$(module).dis
	@ objdump -x $(module).mo >$(module).sym

exports.o: exports.c
	@ $(cc) -c -o $@ $< -D__MODULE_HELPER__ -I ../../../head/ -D__MODULE__ \
	  -fno-builtin
$(apipath)/pcicore.sym: $(toolpath)/misc/mkapi.pl exports.c
	perl $(toolpath)/misc/mkapi.pl pcicore $(srcpath)/src/head/api/pcicore.sym exports.c

exports.s: exports.c
	@ $(cc) -S -o $@ $< -D__MODULE_HELPER__ -I ../../../head/ -D__MODULE__

exports.c: .exports.dir .exports.pag $(CLICKER)/tools/misc/mkexports.pl
	@ perl $(CLICKER)/tools/misc/mkexports.pl $(wildcard *.c)

clean: modclean
	@ $(clean_backup)

