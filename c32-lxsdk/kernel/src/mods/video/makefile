include ../../makefile.$(OSTYPE)

modsources=vm86.c 
modothers=vm86-exc.o
module=process
modcflags = -O3 -fno-builtin -g
targetdir=$(disk)
moddir=..

modname=C32-process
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
