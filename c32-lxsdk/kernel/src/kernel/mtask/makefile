# make file for src/kernel/mem
# make all internal memory objects (C-part of the kernel)
include ../../makefile.$(OSTYPE)

aflags=-fcoff -i ../../head/
cflags=$(extracflags) -I ../../head/ -I../../core/head/ -fno-builtin -O2 -g -Wall
rulebody=../rule.mak

objects=$(patsubst %,$(bin)/$(RECODE)%, \
	thread.o dispatch.o defsched.o events.o evtclass.o evtapi.o\
	ports.o process.o schshare.o mrhyde.o)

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
