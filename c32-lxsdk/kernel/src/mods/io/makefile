include ../../makefile.$(OSTYPE)


# make file for the whole GuIDL project
# CC=$(cc)
# RM=del
SUBDIRS=manager basics ata idelba pci ps2mouse ps2keyboard eth legacy vbe2 atapi
#IDLfiles=./iobasics.idl ./iobroker.idl ./disk.idl
#APIfiles=$(subst .idl,.api,$(subst ./,$(srcpath)/src/head/api/,$(IDLfiles)))

fullsources=$(sources) $(foreach dir,$(SUBDIRS),$(wildcard $(dir)/*.c))
pppsources=$(shell $(pppfilter) $(fullsources))

# re-build every module
all: #api
	@echo "Ppreprocessing on { $(pppsources) }"
	@$(ppp) $(pppsources)
	@ $(makeall)
	@ echo 'all modules made'


#api: $(APIfiles)
#	@ echo $(APIfiles)

%.o: %.c ../head/*
	@ echo 'src/mods : compiling $< ... '
	@ $(cc) $< -c -I ../head/ -O2


clean:
	@ echo 'cleaning...'
	@ -$(rm) *.o
#	@ $(clean_backup)
	$(cleanall)

#$(srcpath)/src/head/api/%.api: %.idl
#	@ perl $(toolpath)/misc/tidy.pl $@ $< 

