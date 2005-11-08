include ../../makefile.$(OSTYPE)

modsources=$(RECODE)user.c $(RECODE)prog.c $(RECODE)binterpr.c \
	   $(RECODE)userkds.c $(RECODE)userstrm.c
modothers=
module=user
modcflags = -O3 -fno-builtin $(C32TARGET)
targetdir=$(disk)
moddir=..

modname=userlevel
modtarget=0x200000
modtype=kernal --x-auto --x-mihdr MDEP process

moddebug=-dblevel 0
slang-extra=-dblevel 0

include ../makemod.$(OSTYPE)

all: $(modothers) $(targetdir)/$(module).kmd

%.o: %.asm
	@ $(asm) -f$(objformat) -o $@ $< -i ../../head/asm/

clean: modclean
	@ $(clean_backup)
