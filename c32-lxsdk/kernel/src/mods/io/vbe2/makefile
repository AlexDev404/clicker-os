include ../../../makefile.$(OSTYPE)

modsources=$(RECODE)vm86.c $(RECODE)iodisplay.c
modothers=vm86-exc.o ctx.o
module=vbe2
modcflags = -O3 -fno-builtin -g -I ../include
targetdir=$(disk)
moddir=../..

modname=vbe-driver
modtarget=0x200000
modtype=kernal --x-auto --x-mihdr MDEP pager2
drvnfo=.drvnfo.bin

#moddebug=-dblevel 15
#slang-extra=-dblevel 0

include ../../makemod.$(OSTYPE)

all: $(modothers) $(targetdir)/$(module).drv

%.o: %.asm
	@ $(asm) -f$(objformat) -o $@ $< -i ../../head/asm/


clean: modclean
	@ $(clean_backup)
