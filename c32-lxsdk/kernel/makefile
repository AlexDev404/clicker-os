# kernel/
include config.$(OSTYPE)
dosflags=/v /d /c /3
version=$(shell version.exe)
vershort=$(shell version.exe _ --short)
zipsrc=-ex -r -p -xzips/*.* -xtrash/*.* -xsrc/html/*.* -xinfo/*.* -xmisc/*.* -xbin/*.*
zipmisc=-ex -r -p -xmisc/*.exe misc/*.*
zipinfo=-ex -r -p info/*.*
sosdebugflags=-d__NOKEY__ -d__NEVER_MARKER__

kernelname=bin/test.o
kernelflags=-f$(objformat) -ltest.tst -i src/head/ -i src/init/
# core kernel object files
CoreObjs=bin/kernel.o bin/config.o bin/control.o bin/memmap.o	\
	bin/interrpt.o bin/display.o bin/mutex.o \
	bin/init.o bin/kalloc.o bin/krefs.o bin/paging.o bin/selector.o \
	bin/clock.o bin/errlog.o bin/sfsmap.o bin/usercopy.o

# auto-generated object files
AutoObjs=bin/autoinit.o bin/exports.o

DebugObjs=bin/showinfo.o bin/debug.o bin/hardebug.o
# bin/dbkds.o bin/dbpannel.o

MemObjs=bin/lostzone.o bin/blocman.o bin/memobj.o bin/cellman.o \
	bin/pgsvc.o bin/usrheap.o bin/bitmem.o bin/bufmem.o

KoLibObjs=bin/setAvl.o bin/saCursor.o bin/setBtree.o bin/sbCursor.o \
	  bin/vsets.o bin/list.o bin/string.o bin/sem.o bin/msgq.o \
	  bin/rwshare.o bin/compare.o

KdsObjs=bin/naming.o bin/service.o bin/objects.o bin/interfce.o \
	bin/services.o bin/modules.o bin/interner.o bin/kdsobj.o

TaskObjs=bin/thread.o bin/dispatch.o bin/defsched.o bin/events.o bin/process.o\
	bin/schshare.o bin/procman.o
#bin/resource.o

kernelobjs=$(CoreObjs) $(DebugObjs) $(MemObjs) $(KoLibObjs) $(KdsObjs) \
	   $(AutoObjs) $(TaskObjs)

# building executable files
all:  tools sos kernel modules
	@echo "all done"


kernel: kfiles kernel.kof
	@echo "Kernel built"

modules:
	@echo "Rebuilding modules"
	@$(MAKE) -C src/mods all
	@$(MAKE) -C disk all


# construction de l'image du Kernel
kernel.kof: bin/kernel.$(objextension) $(toolpath)/misc/$(objformat)2sfs$(EXE_SUFFIX)
	@echo "$(objformat)->sfs ..."
	@$(toolpath)/misc/$(objformat)2sfs bin/kernel.$(objextension) -o kernel.kof -dblevel 1

bin/kernel.$(objextension): kern$(OSTYPE).ld $(kernelobjs) 
	@echo "linking kernel ..."
	@$(ld) -T kern$(OSTYPE).ld -o bin/kernel.$(objextension) -s -n $(kernelobjs) -Map kernel.map


bin/test.o: src/test/test.asm
	$(asm) $(kernelflags) $< -o bin/test.o

# construction du kernel
kfiles:
	@echo "initiating kernel compilation ..."
	@$(MAKE) -C src init
	@echo "creating kernel ..."
	@echo "core ..."
	@$(MAKE) -C src/core all
	@echo "internal modules ..."
	@$(MAKE) -C src/kernel all
	@echo "kernel Objects Library ..."
	@$(MAKE) -C src/koLib all
	@echo "auto-init ..."
	@$(MAKE) -C src autoinit
	@echo "exports ..."
	@$(MAKE) -C src exports

# outils de construction
tools:
	@echo "deprecated target tools!"
#	@echo "making tools ..."
#	@$(MAKE) -C misc all


include makeclin.$(OSTYPE)


# divers
dep:
	@echo $(shell nasm -M src/core/kernel.asm -i src/head/ -i src/core/ | misc/depfiltr.exe)

dis:
	@$(ld) -T kernel.ld -o bin/kernel.cff -S -n $(kernelobjs)
	@objdump --headers bin/kernel.cff >kernel.dis
	@objdump --disassemble bin/kernel.cff >>kernel.dis
	@objdump --syms bin/kernel.cff | misc/symfiltr >>kernel.dis

# release
zip:
	@echo `making a release of kernel $(version)`
	@$(zip) zips/kern$(vershort).zip $(zipsrc)
	@$(zip) zips/misc$(vershort).zip $(zipmisc)
	@$(zip) zips/info$(vershort).zip $(zipinfo)

release: zip
	@version --release

evolution: zip
	@version --evolution






