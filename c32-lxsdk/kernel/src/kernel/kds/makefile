# make file for src/kernel/mem
# make all internal memory objects (C-part of the kernel)
include ../../makefile.$(OSTYPE)

aflags=-fcoff -i ../../head/
cflags=$(extracflags) -I ../../head/ -I../../core/head/ -fno-builtin -O2 -g
rulebody=../rule.mak

objects=$(bin)/$(RECODE)naming.o $(bin)/$(RECODE)interfce.o $(bin)/$(RECODE)service.o $(bin)/$(RECODE)objects.o\
        $(bin)/$(RECODE)interner.o $(bin)/$(RECODE)kdsobj.o $(RECODE)kds.c $(bin)/$(RECODE)modhelp.o
sources=$(patsubst %.o,%.c,$(notdir $(objects)))
deps=$(sources:.c=.d)


all:	 $(sources:.c=.d) $(objects)
#	@$(MAKE) -C mem
	@echo "compiling kernel (kds): done"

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

