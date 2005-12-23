objects=lowlevel.o minikernel.o init.o prepare.o
linkscript=barebones.ld
asmheader=../head/asm

all: kicker.img
clean: 
	-rm -f *.o
	-rm -f *~ 
	-rm -f kicker


%.o: %.asm $(asmheader)/*.ash *.ash
	nasm -felf $< -I $(asmheader) -d__NO_UNDERSCORE__ -d__DEBUG__ -w+orphan-labels

lowlevel.o: lowlevel.asm *.inc sos*.asm multiboot.asm

%.o: %.c
	$(CC) -c $< -Wall -nostdlib -nostartfiles -nodefaultlibs -I ../head -I $CLICKER/include -fno-builtin

kicker: $(objects) $(linkscript) Makefile
	ld -T $(linkscript) -o $@.elf $(objects) -Map kicker.map
	strip $@.elf -o $@

kicker.img: grub_disk.img kicker
	cp grub_disk.img kicker.img
	mcopy -i kicker.img kicker ::

