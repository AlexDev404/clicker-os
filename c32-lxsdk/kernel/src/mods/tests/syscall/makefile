include ../../../makefile.$(OSTYPE)

modsources=./usertest.c
modothers=embed.o
module=scalltst
modcflags = -O3 -fno-builtin
targetdir=$(disk)
moddir=../..

modname=systemcall-test
modtarget=0x200000
modtype=kernal --x-auto

moddebug=-dblevel 0
slang-extra=-dblevel 0

include ../../makemod.$(OSTYPE)

PRGSIZE=256


all: $(targetdir)/$(module).kmd copy-$(OSTYPE)


copy-DOS: testprg.prg
	copy testprg.prg ..\..\..\..\disk

copy-linux: testprg.prg
	cp testprg.prg ../../../../disk

dis: $(module).mo
	@ objdump -d $(module).mo >$(module).dis
	@ objdump -x $(module).mo >$(module).sym

exports.o: exports.c
	@ $(cc) -c -o $@ $< -D__MODULE_HELPER__ -I ../../../head/ -D__MODULE__ \
	  -fno-builtin
exports.s: exports.c
	@ $(cc) -S -o $@ $< -D__MODULE_HELPER__ -I ../../../head/ -D__MODULE__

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

%.prg: %.o $(progmk)
	$(progmk) -i $< -o $@

embed.o: embed.asm load.prg
	@ $(asm) -f$(objformat) $< -o $@

clean: modclean
	@ $(clean_backup)
