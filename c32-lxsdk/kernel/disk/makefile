image=../misc/image.exe
files=$(wildcard *.kmd) $(wildcard *.dat) $(wildcard *.prg)
diskimg=../ramdisk.sfs

all: $(diskimg)

$(diskimg): $(files) $(image)
	@$(image) $(files) -o $(diskimg) -dblevel 0
	@echo "disk image rebuilt"