moddir=../..
include $(moddir)/../makefile.$(OSTYPE)

HIDDEN=.

modsources=./$(HIDDEN)usertest.c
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

$(HIDDEN)%.c: %.c $(CLICKER)/kernel/plugins/*.pl $(CLICKER)/tools/misc/cm.pl
	@ echo "transcoding $<"
	@ perl $(CLICKER)/tools/misc/cm.pl $< out $@

exports.c: .exports.dir .exports.pag $(CLICKER)/tools/misc/mkexports.pl
	@ perl $(CLICKER)/tools/misc/mkexports.pl $(wildcard *.c)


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

# obsolete: ProgramMaker does the job
#test.bin: test.asm
#	@ $(asm) -fbin $< -o $@
#program.bin: program.o
#	objcopy --strip-all --output-target=binary $< $@
#test.prg: test.bin program.bin
#	copy program.bin +test.bin test.prg

%.o: %.asm
#	$(asm) -f$(objformat) $< -o $@
# so far, ProgramMaker only deals with COFF files ...
	$(asm) -fcoff $< -o $@

%.e: %.c
	$(cc) -E $< -I ../../../head -I ../../../core/head >$@

%.prg: %.o $(progmk)
	$(progmk) -i $< -o $@

embed.o: embed.asm test.prg
	@ $(asm) -f$(objformat) $< -o $@

clean: modclean
	@ $(clean_backup)
