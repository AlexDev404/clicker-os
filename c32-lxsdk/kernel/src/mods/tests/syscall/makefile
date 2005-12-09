moddir=../..
include $(moddir)/../makefile.$(OSTYPE)

modsources=$(RECODE)usertest.c
modothers=embed.o
module=scalltst
modcflags = -O3 -fno-builtin -I $(moddir)/io/include
targetdir=$(disk)


modname=systemcall-test
modtarget=0x200000
modtype=kernal --x-mihdr MDEP user

moddebug=-dblevel 0
slang-extra=-dblevel 0

include $(moddir)/makemod.$(OSTYPE)

PRGSIZE=256


all: $(targetdir)/$(module).kmd copy-$(OSTYPE)


copy-DOS: testprg.prg
	copy testprg.prg $(CLICKER)\kernel\disk

copy-linux: testprg.prg
	cp testprg.prg $(CLICKER)/kernel/disk

program.o: program.c makefile
	@ $(cc) -c -o $@ $< -I ../../../head -fno-builtin -DPROGRAM_SIZE=$(PRGSIZE) -DHEADERS_SIZE=0x78

#test.bin: test.asm
#	@ $(asm) -fbin $< -o $@
program.bin: program.o
	objcopy --strip-all --output-target=binary $< $@
#test.prg: test.bin program.bin
#	copy program.bin +test.bin test.prg

%.o: %.asm
#	$(asm) -f$(objformat) $< -o $@
	echo "will be translated with $(progmk)"
	$(asm) -fcoff $< -o $@

%.prg: %.o $(toolpath)/pmk/coffmk
	$(toolpath)/pmk/coffmk -i $< -o $@ -dblevel 15 -dbmask 255

embed.o: embed.asm load.prg
	@ $(asm) -f$(objformat) $< -o $@

clean: modclean
	@ $(clean_backup)
