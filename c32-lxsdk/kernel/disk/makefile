include ../../tools/config.$(OSTYPE)
image=$(CLICKER)/tools/misc/image$(EXE_SUFFIX)
files=$(wildcard *.kmd) $(wildcard *.dat) $(wildcard *.prg) $(wildcard *.drv)
diskimg=../ramdisk.sfs

all: $(diskimg)

$(diskimg): $(files) $(image)
	@$(image) $(files) -o $(diskimg) -dblevel 0
	@echo "disk image rebuilt"
