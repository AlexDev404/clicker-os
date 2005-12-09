# make file for src/kernel/mem
# make all internal memory objects (C-part of the kernel)
include ../../makefile.$(OSTYPE)

aflags=-fcoff -i ../../head/
cflags=$(extracflags) -I $(CLICKER)/include -I ../../head/ -I../../core/head/ -fno-builtin -O2 -g
rulebody=../rule.mak

objects=$(bin)/$(RECODE)blocman.o $(bin)/$(RECODE)cellman.o $(bin)/$(RECODE)selector.o \
	$(bin)/$(RECODE)pgareas.o $(bin)/$(RECODE)pgcore.o $(bin)/$(RECODE)pgmapper.o\
	$(bin)/$(RECODE)moclass.o $(bin)/$(RECODE)moroot.o $(bin)/$(RECODE)memmap.o \
	$(bin)/$(RECODE)bitmem.o $(bin)/$(RECODE)bufmem.o $(bin)/$(RECODE)lostzone.o\
	$(bin)/$(RECODE)pvheap.o $(bin)/$(RECODE)pgzone.o $(bin)/$(RECODE)kimport.o\
	$(bin)/$(RECODE)usercopy.o $(bin)/$(RECODE)private.o

sources=$(subst .o,.c,$(notdir $(objects)))
deps=$(sources:.c=.d)


all:	 $(sources:.c=.d) $(objects)
#	@$(MAKE) -C mem
	@echo "compiling kernel (memobjects): done"

clean:
	@$(rm) *.d
	@$(clean_backup)

%.d:	%.c
	@echo 'dependencies for $< . . .'
	@$(cc) -M $< $(cflags) | $(depend) $<

#	@$(cc) -M $< $(cflags)\
#	 | $(filter2) "bin" $@ $(rulebody) >$@
#	@$(cc) -M $< $(cflags)\
#	 | $(filter) $(bin) $@ $(rulebody:.mak=.dep) >>$@

-include $(sources:.c=.d)

