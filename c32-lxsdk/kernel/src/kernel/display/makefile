# make file for src/kernel/display
# make the display & super-user UI subsystem.
include ../../makefile.$(OSTYPE)

aflags=-fcoff -i ../../head/
cflags=$(extracflags) -I $(CLICKER)/include -I ../../head/ -I../../core/head/ -fno-builtin -O2 -g
rulebody=../rule.mak

objects=$(bin)/$(RECODE)display.o $(bin)/$(RECODE)showinfo.o $(bin)/$(RECODE)errlog.o
sources=$(subst .o,.c,$(notdir $(objects)))
deps=$(sources:.c=.d)


all:	 $(sources:.c=.d) $(objects)
#	@$(MAKE) -C mem
	@echo "compiling kernel (display): done"

clean:
	@$(rm) *.d
	@$(clean_backup)

%.d:	%.c
	@echo 'dependencies for $< . . .'
	@$(cc) -M $< $(cflags) | $(depend) $<

#	@echo 'dependencies for $< . . .'
#	@$(cc) -M $< $(cflags)\
#	 | $(filter2) "bin" $@ $(rulebody) >$@
#	@$(cc) -M $< $(cflags)\
#	 | $(filter) $(bin) $@ $(rulebody:.mak=.dep) >>$@

-include $(sources:.c=.d)
