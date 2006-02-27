include $(CLICKER)/tools/config.$(OSTYPE)
target=$(CLICKER)/kernel/disk

all: $(target)/video.prg

%.o: %.c Makefile
	$(cc) -o $@ $< -I $(CLICKER)/include -I $(CLICKER)/kernel/src/head/ -I$(CLICKER)/kernel/src/mods/io/include -ffreestanding -g -c -fwritable-strings -O2 -fno-common

%.o: %.asm
	nasm -felf $< -o $@

video.lo:video.o font_test.o screen24.o screen32.o embedding.o modlx.ld Makefile
	 ld -T modlx.ld -o video.lo -n -s video.o font_test.o embedding.o screen24.o screen32.o -r

$(target)/video.prg: video.lo $(toolpath)/pmk/$(objformat)mk$(EXE_SUFFIX)
	$(toolpath)/pmk/$(objformat)mk$(EXE_SUFFIX) -i $< -o $@ -dblevel 15 -dbmask 255 --entry "init" --bgthread "repaintscreen"
