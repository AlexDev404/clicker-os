include ../../makefile.$(OSTYPE)

modsources=$(RECODE)vm86.c 
modothers=vm86-exc.o ctx.o
module=vm86vesa
modcflags = -O3 -fno-builtin -g
targetdir=$(disk)
moddir=..

modname=v86-vesa
modtarget=0x200000
modtype=kernal --x-auto --x-mihdr MDEP pager2

#moddebug=-dblevel 15
#slang-extra=-dblevel 0

include ../makemod.$(OSTYPE)

all: $(modothers) $(targetdir)/$(module).kmd

%.o: %.asm
	@ $(asm) -f$(objformat) -o $@ $< -i ../../head/asm/


clean: modclean
	@ $(clean_backup)
