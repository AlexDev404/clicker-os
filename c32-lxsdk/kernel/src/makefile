include makefile.$(OSTYPE)
d2u=dos2unix
autoinit=$(bin)/autoinit.o
exports=$(bin)/exports.o

cflags=-I $(CLICKER)/include -I head/ -I core/head/ -fno-builtin -O2 -g

subs=kernel kernel/enhanced kernel/mem kernel/tests core/mem koLib kernel/kds\
	kernel/mtask kernel/display
fullsources=$(sources) $(foreach dir,$(subs),$(wildcard $(dir)/*.c))
pppsources=$(shell $(pppfilter) $(fullsources))

cmsources=$(shell grep -l "^@plugin" * -r | grep -v "mods")
export CMSYMBOLS_OPTIONS=recursive

all:
	@$(MAKE) -C idl
	@$(MAKE) -C core
	@$(MAKE) -C kernel
	@$(MAKE) -C koLib

make-idl:
	@$(MAKE) -C idl

ppp: make-idl
	@echo "Ppreprocessing on { $(pppsources) }"
	@$(ppp) $(pppsources)
	@echo "transcoding on { $(cmsources) }"
	@perl $(CLICKER)/tools/misc/cm.pl $(cmsources) autoprefix .

init: head/version.h ppp

head/version.h: ../version.id $(verfltr)
	@echo "making version.h ..."
	@$(cat) $(versionId) | $(verfltr) "Clicker32" >$@

autoinit: $(autoinit)
	@echo "auto-init done"

$(autoinit): autoinit.c
	@echo "compiling autoinit ..."
	@$(cc) -c -o $@ $< $(cflags)
	@objcopy $@ --rename-section .text=.init --rename-section .rodata=.initdataro --rename-section .data=.initdata

autoinit.c: $(fullsources)
	@echo "rebuilding autoinit.c ..."
	$(mkinit) $(fullsources) >autoinit.c

exports: $(exports) head/api/kernel.sym
	@echo "kds-exports done"
$(exports): .exports.c
	@ echo "compiling kds-exports ..."
	@ $(cc) -c -o $@ $< $(cflags) -I head/ -D__DEBUG_C

#generates name translations.
#usage : mkapi.pl <module name> <output file> {<input files>}
#head/api/kernel.sym: exports.c
#	@ perl $(toolpath)/misc/mkapi.pl kernel $@ $< 

.exports.c: $(CMSYMBOLS_EXPORT_FILE).dir $(CMSYMBOLS_EXPORT_FILE).pag $(toolpath)/misc/mkexports.pl
	@ echo "rebuilding $@ using $(CMSYMBOLS_EXPORT_FILE) ..."
	@ perl $(toolpath)/misc/mkexports.pl $(patsubst $(bin)/.%.o,%.c,$(wildcard $(bin)/.*.o)) kds.c

#exports.c : $(slangsources) $(slang)
#	@ echo "rebuilding kds-exports ..."
#	$(slang) $(components) -o exports.c $(slangflags) 
#-dblevel 6 -dbmask 191 -dbfile debug.out -dbnokey



dos2unix:
	@$(MAKE) dos2unix -C core
	@$(MAKE) dos2unix -C kernel
	@$(MAKE) dos2unix -C head

clean:
	@$(MAKE) clean -C kicker
	@$(MAKE) clean -C core
	@$(MAKE) clean -C kernel
	@$(MAKE) clean -C koLib
	@$(MAKE) clean -C mods
	@$(MAKE) clean -C head
	@-$(rm) .exports.pag .exports.dir
	@-$(rm) $(CLICKER)/.kdsidl.pag $(CLICKER)/.kdsidl.dir
	@$(clean_backup)
