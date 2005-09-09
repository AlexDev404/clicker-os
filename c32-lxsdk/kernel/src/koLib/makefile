# make file for src/koLib
# make all internal kernel Objects 
include ../makefile.$(OSTYPE)
aflags=-fcoff -i ../head/
cflags=$(extracflags) -I $(CLICKER)/include -I ../head/ -fno-builtin -O4 -g -Wall
rulebody=rule.mak

objects=$(bin)/$(RECODE)setAvl.o $(bin)/$(RECODE)saCursor.o \
	$(bin)/setBtree.o $(bin)/$(RECODE)sbCursor.o \
	$(bin)/$(RECODE)vsets.o  $(bin)/$(RECODE)compare.o \
	$(bin)/$(RECODE)list.o $(bin)/$(RECODE)string.o \
	$(bin)/$(RECODE)sem.o $(bin)/$(RECODE)msgq.o $(bin)/$(RECODE)rwshare.o\
	$(bin)/$(RECODE)krefs.o $(bin)/$(RECODE)bitfield.o $(bin)/$(RECODE)arrays.o
sources=$(subst .o,.c,$(notdir $(objects)))
deps=$(sources:.c=.d)


all:	 $(sources:.c=.d) $(objects)
	echo "compiling koLib: done"

clean:
	@$(rm) *.d
	@$(clean_backup)

%.d:	%.c
	@echo 'dependencies for $< . . .'
	@$(cc) -M $< $(cflags) | $(depend) $<


#%.d:	%.c
#	@echo 'dependencies for $< . . .'
#	@$(cc) -M $< $(cflags)\
#	 | $(filter2) "bin" $@ $(rulebody) >$@
#	@$(cc) -M $< $(cflags)\
#	 | $(filter) $(bin) $@ $(rulebody:.mak=.dep) >>$@

-include $(sources:.c=.d)

