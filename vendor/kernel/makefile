include config.$(OSTYPE)
dosflags=/v /d /c /3
version=$(shell version.exe)
vershort=$(shell version.exe _ --short)
zipsrc=-ex -r -p -xzips/*.* -xtrash/*.* -xsrc/html/*.* -xinfo/*.* -xmisc/*.* -xbin/*.*
zipmisc=-ex -r -p -xmisc/*.exe misc/*.*
zipinfo=-ex -r -p info/*.*
sosdebugflags=-d__NOKEY__ -d__NEVER_MARKER__
RM= -rm
#*/




if=test

#sosflags=-isrc/head/ -i src/head/asm/ -isrc/init/ -d__XMS_SUPPORT__ -fobj -g
#sosflopflags=-isrc/head -isrc/head/asm/ -isrc/sosflppy/ -fobj -g
#soscomflags=-isrc/head/ -i src/head/asm/ -isrc/init/ -d__XMS_SUPPORT__ -g

kernelname=bin/test.o
kernelflags=-fcoff -ltest.tst -i src/head/ -i src/init/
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


include makefile.sos


#floppy: fos.exe
#	@echo "Floppy Operating System built"

#sos:  sos.exe
#	@echo "Small Operating System build"

kernel: kfiles kernel.kof
	@echo "Kernel built"

modules:
	@echo "Rebuilding modules"
	@$(MAKE) -C src/mods all
	@$(MAKE) -C disk all


#fos.exe: bin/floader.obj
#	@echo "cannot auto-build: use"
#	@echo `$(doslink) init/loader,sos $(dosflags)`
#	@echo "to finish building SOS"

# building small operating system
#sos.exe: bin/loader.obj
#	@echo "cannot auto-build: use"
#	@echo `$(doslink) init/loader,sos $(dosflags)`
#	@echo "to finish building SOS"

#bin/floader.obj:src/sosflppy/loader.asm src/head/asm/global.ash \
#		src/head/asm/enhance.ash src/head/asm/debug.ash \
#		src/head/asm/cpu.inc src/head/asm/vregiste.ash \
#		src/head/asm/process.ash src/head/asm/sos.ash \
#		src/sosflppy/loader.ash src/sosflppy/sosdata.asm \
#		src/sosflppy/gdt.inc src/sosflppy/sos32.asm \
#		src/head/asm/sosapi.ash src/sosflppy/hosts/flat.asm 
#	$(asm) -r
#	$(asm) $(sosflopflags) $< -o bin/floader.obj $(sosdebugflags)
#
#bin/loader.obj: src/init/loader.asm src/head/asm/global.ash \
#		src/head/asm/enhance.ash src/head/asm/debug.ash \
#		src/head/asm/cpu.inc src/head/asm/vregiste.ash \
#		src/head/asm/process.ash src/head/asm/sos.ash \
#		src/init/loader.ash src/init/sosdata.asm \
#		src/init/gdt.inc src/init/sos32.asm \
#		src/head/asm/sosapi.ash src/init/hosts/flat.asm \
#		src/init/hosts/vcpi.asm
#	$(asm) -r
#	$(asm) $(sosflags) $< -o bin/loader.obj $(sosdebugflags)


# construction de l'image du Kernel
kernel.kof: bin/kernel.cof misc/coff2sfs.exe
	@echo "coff->sfs ..."
	@misc/coff2sfs.exe bin/kernel.cof -o kernel.kof -dblevel 1

bin/kernel.cof: kernel.ld $(kernelobjs) 
	@echo "linking kernel ..."
	@$(ld) -T kernel.ld -o bin/kernel.cof -s -n $(kernelobjs) -Map kernel.map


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
	@echo "making tools ..."
	@$(MAKE) -C misc all


# nettoyage
cleaner: clean
	@$(MAKE) -C misc clean
	@del trash/*.*
	@$(RM) bin/*.o


clean:
	$(RM) bin/*.cof
	$(RM) bin/*.obj
	$(RM) kernel.map
	$(RM) sos.exe
	$(RM) bin\kernel.kof
	$(RM) kernel.kof
	$(RM) loader.lst
#	$(MAKE) -C src/mods clean
	$(MAKE) -C src clean
#	$(MAKE) -C src/kernel clean
#	$(MAKE) -C src/koLib clean
#	$(MAKE) -C src/head clean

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






