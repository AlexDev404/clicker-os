# make file for src/kernel
# make all internal modules (C-part of the kernel)
include ../makefile.$(OSTYPE)

aflags=-fcoff -i ../head/
cflags=-I ../head/ -I ../core/head/ -fno-builtin -O2 -g
rulebody=rule.mak

objects=$(bin)/interrpt.o $(bin)/display.o $(bin)/debug.o \
	$(bin)/init.o $(bin)/showinfo.o $(bin)/kalloc.o \
	$(bin)/services.o $(bin)/modules.o $(bin)/clock.o \
	$(bin)/errlog.o $(bin)/hardebug.o $(bin)/sfsmap.o \
	$(bin)/usercopy.o
#$(bin)/resource.o

sources=$(subst .o,.c,$(notdir $(objects)))
#*/
deps=$(sources:.c=.d)
initlist=autoinit.c

all:	 $(deps) $(objects) $(autoinit)
	@$(MAKE) -C mem
	@$(MAKE) -C kds
	@$(MAKE) -C mtask
	@echo "compiling kernel: done"

infos:
	@echo "infos:"
	$(foreach f,$(fullsources),$(shell $(initfilterh) $(f) >>truc.c))

clean:
	@$(rm) *.d
	@$(MAKE) -C mem clean
	@$(MAKE) -C kds clean
	@$(MAKE) -C mtask clean
	@$(clean_backup)
	@$(rm) autoinit.c


%.d:	%.c
	@echo 'dependencies for $< . . .'
	@$(cc) -M $< $(cflags)\
	 | $(filter2) "bin" $@ $(rulebody) >$@
	@$(cc) -M $< $(cflags)\
	 | $(filter) $(bin) $@ $(rulebody:.mak=.dep) >>$@

-include $(sources:.c=.d)

