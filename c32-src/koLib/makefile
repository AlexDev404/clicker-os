# make file for src/koLib
# make all internal kernel Objects 
include ../makefile.$(OSTYPE)
aflags=-fcoff -i ../head/
cflags=-I ../head/ -fno-builtin -O4 -g
rulebody=rule.mak

objects=$(bin)/mutex.o $(bin)/setAvl.o $(bin)/saCursor.o $(bin)/setBtree.o \
	$(bin)/sbCursor.o $(bin)/vsets.o $(bin)/list.o $(bin)/string.o \
	$(bin)/sem.o $(bin)/msgq.o $(bin)/rwshare.o $(bin)/compare.o \
	$(bin)/krefs.o
sources=$(subst .o,.c,$(notdir $(objects)))
deps=$(sources:.c=.d)


all:	 $(sources:.c=.d) $(objects)
	echo "compiling koLib: done"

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

