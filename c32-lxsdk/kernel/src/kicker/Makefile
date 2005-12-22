objects=lowlevel.o minikernel.o prepare.o 
linkscript=barebones.ld
asmheader=../head/asm

all: kicker.img
clean: 
	-rm -f *.o
	-rm -f *~ 
	-rm -f kicker


%.o: %.asm $(asmheader)/*.ash *.ash
	nasm -felf $< -I $(asmheader)

lowlevel.o: lowlevel.asm *.inc sos*.asm multiboot.asm

%.o: %.c
	gcc -c $< -Wall -nostdlib -nostartfiles -nodefaultlibs

kicker: $(objects)
	ld -T $(linkscript) -o $@ $?

kicker.img: grub_disk.img kicker
	cp grub_disk.img kicker.img
	mcopy -i kicker.img kicker ::

