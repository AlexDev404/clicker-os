# makefile for src/core directory:
# make the assembler-core of the kernel.
#---------------------------------------
# General variables
d2u=dos2unix
include ../makefile.$(OSTYPE)

# flags, etc.
aflags=-f$(objformat) -i ../head/asm/ -i head/ -d__DEBUG__ -d__NEVER_MARKER__
rulebody=rule.mak
# lists
sources=kernel.asm config.asm control.asm
objects=$(bin)/kernel.o $(bin)/config.o $(bin)/control.o
deps=$(sources:.asm=.d)
truc=$(shell echo $(objects),$(sources),$(deps)

all:	$(objects) $(deps) subs
	@echo "compiling kernel core: done"

clean:
	@$(rm) *.d
#	@$(MAKE) -C mem clean -- OBSOLETE 
	@$(clean_backup)


%.lst: %.asm
	$(asm) $< -l $@ $(aflags)

%.d:	%.asm
	@echo 'dependencies for $< . . .'
	@$(asm) -M $< $(aflags) \
	 | $(filter2) "bin" $@ $(rulebody) >$@
	@$(asm) -M $< $(aflags) \
	 | $(filter) $(bin) $@ $(rulebody:.mak=.dep) >>$@

info:
	@echo "sources = $(sources)"
	@echo "bins =$(objects)"
	@echo "deps =$(deps)"
	@echo "target path=$(bin)"

FORCE:

subs:	FORCE
	@echo "processing subdirectories"
#	$(MAKE) -C mem

dos2unix:
	@$(MAKE) dos2unix -C head
#	@$(MAKE) dos2unix -C mem
	@$(d2u) $(sources)

-include $(deps)


