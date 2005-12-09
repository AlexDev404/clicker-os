# make file for src/kernel
# make all internal modules (C-part of the kernel)
include ../makefile.$(OSTYPE)

aflags=-fcoff -i ../head/
cflags=$(extracflags) -I $(CLICKER)/include -I ../head/ -I ../core/head/ -fno-builtin -O2 -g
rulebody=rule.mak

objects=$(bin)/$(RECODE)interrpt.o $(bin)/$(RECODE)debug.o \
	$(bin)/$(RECODE)init.o $(bin)/$(RECODE)kalloc.o \
	$(bin)/$(RECODE)services.o $(bin)/$(RECODE)modules.o $(bin)/$(RECODE)clock.o \
	$(bin)/$(RECODE)hardebug.o $(bin)/$(RECODE)sfsmap.o $(bin)/$(RECODE)tracking.o

#$(bin)/resource.o

sources=$(subst .o,.c,$(notdir $(objects)))
#*/
deps=$(sources:.c=.d)
initlist=autoinit.c

all:	 $(deps) $(objects) $(autoinit)
	@$(MAKE) -C display
	@$(MAKE) -C mem
	@$(MAKE) -C kds
	@$(MAKE) -C mtask
	@echo "compiling kernel: done"

infos:
	@echo "infos:"
	$(foreach f,$(fullsources),$(shell $(initfilterh) $(f) >>truc.c))

clean:
	@$(rm) *.d
	@$(MAKE) -C display clean
	@$(MAKE) -C mem clean
	@$(MAKE) -C kds clean
	@$(MAKE) -C mtask clean
	@$(clean_backup)
	@$(rm) autoinit.c


%.d:	%.c
	@echo 'dependencies for $< . . .'
	@$(cc) -M $< $(cflags) | $(depend) $<

-include $(sources:.c=.d)

