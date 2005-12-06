# make file for src/kernel/mem
# make all internal memory objects (C-part of the kernel)
include ../../makefile.$(OSTYPE)

cflags=$(extracflags) -I $(CLICKER)/include -I ../../head/ -I../../core/head/ -O2 -g -Wall -fno-strict-aliasing
# -fno-builtin does no good ...
#rulebody=../rule.mak

objects=$(patsubst %.o,$(bin)/$(RECODE)%.o,\
	naming.o interfce.o service.o objects.o interner.o kdsobj.o\
	$(RECODE)kds.c modhelp.o domains.o modload.o)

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

