BLOCKSIZE=512
tools = pad exe2boot pad2 config
sos = fsos.exe
cfg= 
kernel-image=$(CLICKER)/kernel/kernel.kof
disk-image=$(CLICKER)/kernel/ramdisk.sfs
all: $(tools) $(kernel-image) $(disk-image) disk.bin

tools: $(tools)

kernel.kof: $(kernel-image)
	-rm kernel.kof
	ln -s $(CLICKER)/kernel/kernel.kof kernel.kof

ramdisk.sfs: $(disk-image)
	-rm ramdisk.sfs
	ln -s $(CLICKER)/kernel/ramdisk.sfs ramdisk.sfs


$(sos):
	@echo get fsos.exe with make floppy
	@echo or download it at http://prdownloads.sourceforge.net/clicker/fsos.exe?download

disk.bin: bootsect.bin sos.bin kernel.kof ramdisk.sfs $(tools)
	@echo "making disk.bin"
	cp bootsect.bin disk.bin
	./config $(cfg)| ./pad2 $(BLOCKSIZE) >>disk.bin
	./pad $(BLOCKSIZE) 34 >>disk.bin
	cat sos.bin >>disk.bin
	cat $(kernel-image) | ./pad2 $(BLOCKSIZE) >>disk.bin
	cat $(disk-image) | ./pad2 $(BLOCKSIZE) >>disk.bin
	@echo " * * * * * CONGRATULATIONS * * * * * * *"
	@echo " * Your Floppy Disk Image is now ready *"
	@echo " * Just cp disk.bin >/dev/fd0 on a free*"
	@echo " * 1.44Mb floppy disk to boot Clicker  *"
	@echo " *-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*"

pad2: pad2.c
	@echo "making tool $<"
	gcc -o $@ $<

pad: pad.c
	@echo "making tool $<"
	gcc -o pad pad.c

exe2boot: mzexe.c
	@echo "making tool $<"
	gcc -o exe2boot mzexe.c misc/debug.o -I misc/ -g

bootsect.bin: bootsect.asm defs.ash toload.ash util.asm
	@echo "creating boot sector from $?"
	nasm -fbin -o bootsect.bin bootsect.asm

toload.ash: $(sos)
	@echo "generating $(sos) localisation infos"
	./exe2boot $(sos) >toload.ash

sos.bin: $(sos)
	@echo "generating $(sos) localisation infos"
	./exe2boot $(sos) >toload.ash

config: cfgmaker.c
	@echo "making tool $<"
	gcc -o config cfgmaker.c -I $(CLICKER)/kernel/src/head/ -g

clean: $(OSTYPE)-clean

linux-clean:
	@-rm *~ 2>/dev/null
	@-rm toload.ash 2>/dev/null
	@-rm *.bin 2>/dev/null
	@-rm $(tools) 2>/dev/null
	@-rm kernel.kof ramdisk.sfs