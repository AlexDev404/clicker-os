include ../makefile.$(OSTYPE)

# make file for the whole GuIDL project
# CC=$(cc)
# RM=del
SUBDIRS=debug memobjs tests modman pgdebug procman pager2
#  pager2 user process ee io
# modsupport is now obsolete ...
#modsupport=default.o shower.o memory.o threads.o hardware.o shwr.o process.o
mods-start=debug pgdebug memobjs
mods-more=modman
fullsources=$(sources) $(foreach dir,$(SUBDIRS),$(wildcard $(dir)/*.c))
pppsources=$(shell $(pppfilter) $(fullsources))

# re-build every module
all: $(modsupport) $(disk)/modlist.dat $(disk)/modlist2.dat
	@echo "Ppreprocessing on { $(pppsources) }"
	@$(ppp) $(pppsources)
	@ $(makeall)
	@ echo 'all modules made'

lists: makefile $(disk)/modlist.dat $(disk)/modlist2.dat
	@ echo "creating lists."

$(disk)/modlist.dat: makefile $(modlist)
	@ echo 'writing list'
	@ $(modlist) -o $@ $(mods-start) -dblevel 0

$(disk)/modlist2.dat: makefile $(modlist)
	@ echo 'writing list'
	@ $(modlist) -o $@ $(mods-more) -dblevel 0

%.o: %.c ../head/*
#	@ echo 'src/mods : compiling $< ... '
	@ echo 'modsupport $< is now obsolete ...'
#	@ $(cc) $< -c -I ../head/ -O2 -ffreestanding


clean:
	@ echo 'cleaning...'
	@ -$(rm) *.o
	@ $(clean_backup)
	$(cleanall)

