moddir=../..
include $(moddir)/../makefile.$(OSTYPE)

modsources=$(RECODE)usertest.c
modothers=embed.o
module=usertest
modcflags = -O3 -fno-builtin $(C32TARGET)
targetdir=$(disk)


modname=userlevel-test
modtarget=0x200000
modtype=kernal --x-mihdr MDEP user

moddebug=-dblevel 0
slang-extra=-dblevel 0

include $(moddir)/makemod.$(OSTYPE)

PRGSIZE=256


all: $(targetdir)/$(module).kmd


program.o: program.c makefile
	@ $(cc) -c -o $@ $< -I ../../../head -fno-builtin -DPROGRAM_SIZE=$(PRGSIZE) -DHEADERS_SIZE=0x78


%.o: %.asm
# so far, ProgramMaker only deals with COFF files ...
	$(asm) -fcoff $< -o $@

%.prg: %.o $(toolpath)/pmk/coffmk
	$(toolpath)/pmk/coffmk -i $< -o $@ -dblevel 15 -dbmask 255

embed.o: embed.asm test.prg
	@ $(asm) -f$(objformat) $< -o $@

clean: modclean
	@ $(clean_backup)
