objects=lowlevel.o minikernel.o init.o prepare.o
linkscript=barebones.ld
asmheader=../head/asm/

asmflags=-d__NO_UNDERSCORE__ -d__DEBUG__ -w+orphan-labels -d__KERNEL_PRESENT__ -d__NOKEY__ -d__NEVER_MARKER__
generated=kernel.elf kicker.img kicker.elf ramdisk.sfs ramdisk.sfs.gz kicker.map
all: kicker.img
clean: 
	-rm -f *.o
	-rm -f *~ 
	-rm -f $(generated)


%.o: %.asm $(asmheader)/*.ash *.ash
	nasm -felf $< -I$(asmheader) $(asmflags)

lowlevel.o: lowlevel.asm *.inc sos*.asm multiboot.asm

%.o: %.c
	$(CC) -c $< -Wall -nostdlib -nostartfiles -nodefaultlibs -I ../head -I $(CLICKER)/include -fno-builtin -O2 -g

kicker: $(objects) $(linkscript) Makefile kernel.elf
	ld -T $(linkscript) -o $@.elf $(objects) -Map kicker.map
	strip $@.elf -o $@

ramdisk.sfs: $(CLICKER)/kernel/ramdisk.sfs
	cp $< .
#	gzip -f ramdisk.sfs

#kernel.elf: $(CLICKER)/kernel/bin/kernel.elf
#	ln -s $<
#	cp $< .
#	echo "DOH ??"

kicker.img: grub_disk.img kicker ramdisk.sfs menu.cfg
	cp grub_disk.img kicker.img
	mcopy -i kicker.img kicker ::
	mcopy -i kicker.img ramdisk.sfs ::
	mcopy -o -i kicker.img menu.cfg ::boot/

