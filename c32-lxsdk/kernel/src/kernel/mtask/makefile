# make file for src/kernel/mem
# make all internal memory objects (C-part of the kernel)
include ../../makefile.$(OSTYPE)

aflags=-fcoff -i ../../head/
cflags=$(extracflags) -I ../../head/ -I../../core/head/ -fno-builtin -O2 -g -Wall
rulebody=../rule.mak

objects=$(bin)/$(RECODE)thread.o $(bin)/$(RECODE)dispatch.o $(bin)/$(RECODE)defsched.o\
	$(bin)/$(RECODE)events.o $(bin)/$(RECODE)evtclass.o $(bin)/$(RECODE)evtapi.o $(bin)/$(RECODE)ports.o\
	$(bin)/$(RECODE)process.o $(bin)/$(RECODE)schshare.o $(bin)/$(RECODE)mrhyde.o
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
	@$(cc) -M $< $(cflags) | $(depend) $<


-include $(sources:.c=.d)
