include ../../../makefile.$(OSTYPE)

CFLAGS=-g 
modsources=./atascan.c ./atakds.c ./atacore.c ./ataqueue.c
module=ata
modcflags = -O3 -fno-builtin -ffreestanding -I ../include $(C32TARGET)
targetdir=$(disk)
moddir=../..

modname=ATA-bus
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
$(apipath)/atacore.sym: $(toolpath)/misc/mkapi.pl exports.c
	perl $(toolpath)/misc/mkapi.pl atacore $(srcpath)/src/head/api/atacore.sym exports.c

exports.s: exports.c
	@ $(cc) -S -o $@ $< -D__MODULE_HELPER__ -I ../../../head/ -D__MODULE__

clean: modclean
	@ $(clean_backup)

