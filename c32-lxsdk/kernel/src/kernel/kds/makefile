# make file for src/kernel/mem
# make all internal memory objects (C-part of the kernel)
include ../../makefile.$(OSTYPE)

cflags=$(extracflags) -I $(CLICKER)/include -I ../../head/ -I../../core/head/ -fno-builtin -O2 -g -Wall -fno-strict-aliasing
#rulebody=../rule.mak

objects=$(bin)/$(RECODE)naming.o $(bin)/$(RECODE)interfce.o $(bin)/$(RECODE)service.o $(bin)/$(RECODE)objects.o\
        $(bin)/$(RECODE)interner.o $(bin)/$(RECODE)kdsobj.o $(RECODE)kds.c $(bin)/$(RECODE)modhelp.o $(bin)/$(RECODE)domains.o
sources=$(patsubst %.o,%.c,$(notdir $(objects)))
deps=$(sources:.c=.d)


all:	 $(sources:.c=.d) $(objects)
	@echo "compiling kernel (kds): done"

clean:
	@$(rm) *.d
	@$(clean_backup)

%.d:	%.c
	@echo 'dependencies for $< . . .'
	@$(cc) -M $< $(cflags) | $(depend) $<

-include $(sources:.c=.d)

