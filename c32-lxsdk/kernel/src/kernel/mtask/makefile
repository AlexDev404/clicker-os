# make file for src/kernel/mem
# make all internal memory objects (C-part of the kernel)
include ../../makefile.$(OSTYPE)

aflags=-fcoff -i ../../head/
cflags=-I ../../head/ -I../../core/head/ -fno-builtin -O2 -g
rulebody=../rule.mak

objects=$(bin)/thread.o $(bin)/dispatch.o $(bin)/defsched.o $(bin)/events.o \
	$(bin)/process.o $(bin)/schshare.o $(bin)/procman.o $(bin)/evtclass.o
sources=$(subst .o,.c,$(notdir $(objects)))
deps=$(sources:.c=.d)


all:	 $(sources:.c=.d) $(objects)
#	@$(MAKE) -C mem
	@echo "compiling kernel (multitasking): done"

clean:
	@$(rm) *.d
	@$(clean_backup)

%.d:	%.c
	@echo 'dependencies for $< . . .'
	@$(cc) -M $< $(cflags)\
	 | $(filter2) "bin" $@ $(rulebody) >$@
	@$(cc) -M $< $(cflags)\
	 | $(filter) $(bin) $@ $(rulebody:.mak=.dep) >>$@

-include $(sources:.c=.d)
