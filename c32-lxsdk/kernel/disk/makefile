include ../../tools/config.$(OSTYPE)
image=$(CLICKER)/tools/misc/image$(EXE_SUFFIX)
files=$(wildcard *.kmd) $(wildcard *.dat) $(wildcard *.prg) $(wildcard *.drv)
diskimg=../ramdisk.sfs

all: $(diskimg)

$(diskimg): $(files) $(image)
	@$(image) $(files) -o $(diskimg) -dblevel 0
	@echo "disk image rebuilt"

# watch out! there are lot of things we need to clean up.
# .KMD : modules produced by src/mods/
# .DRV : drivers modules (from src/mods/io/)
# .DAT : modules lists (from src/mods/)
# .PRG : user-mode programs
clean:
	@-$(RM) *.kmd
	@-$(RM) *.drv
	@-$(RM) *.dat
	@-$(RM) *.prg
	@-$(CLEANUP)
