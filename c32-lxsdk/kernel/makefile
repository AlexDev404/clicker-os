# kernel/
include config.$(OSTYPE)
include makesos.$(OSTYPE)


dosflags=/v /d /c /3
version=$(shell version.exe)
vershort=$(shell version.exe _ --short)
zipsrc=-ex -r -p -xzips/*.* -xtrash/*.* -xsrc/html/*.* -xinfo/*.* -xmisc/*.* -xbin/*.*
zipmisc=-ex -r -p -xmisc/*.exe misc/*.*
zipinfo=-ex -r -p info/*.*
sosdebugflags=-d__NOKEY__ -d__NEVER_MARKER__

kernelname=bin/test.o
kernelflags=-f$(objformat) -ltest.tst -i src/head/ -i src/init/

# object files that have not been recoded.
# note that these files are ommitted when using kicker for initialization
AsmObjs=bin/kernel.o bin/config.o bin/$(RECODE)init.o

# core kernel object files
CoreObjs=$(patsubst bin/%,bin/$(RECODE)%,\
	bin/memmap.o bin/interrpt.o bin/display.o\
	bin/kalloc.o bin/krefs.o bin/selector.o \
	bin/clock.o bin/errlog.o bin/sfsmap.o bin/usercopy.o) bin/control.o
#bin/mutex.o \ not found ...

# auto-generated object files
AutoObjs=bin/autoinit.o bin/exports.o

DebugObjs=$(patsubst bin/%,bin/$(RECODE)%,\
	bin/showinfo.o bin/debug.o bin/hardebug.o bin/tracking.o)

MemObjs=$(patsubst bin/%,bin/$(RECODE)%,\
	bin/lostzone.o bin/blocman.o bin/moclass.o bin/cellman.o \
	bin/bitmem.o bin/bufmem.o bin/pgcore.o bin/pgareas.o bin/moroot.o\
	bin/pgmapper.o bin/pvheap.o bin/pgzone.o bin/kimport.o bin/private.o) 

KoLibObjs=$(patsubst bin/%,bin/$(RECODE)%,\
	bin/setAvl.o bin/saCursor.o bin/sbCursor.o\
	bin/vsets.o bin/list.o bin/string.o bin/sem.o bin/msgq.o \
	bin/rwshare.o bin/compare.o bin/bitfield.o bin/arrays.o) bin/setBtree.o 

KdsObjs=$(patsubst bin/%,bin/$(RECODE)%,\
	bin/naming.o bin/service.o bin/objects.o bin/interfce.o bin/domains.o\
	bin/services.o bin/modules.o bin/interner.o bin/kdsobj.o bin/modload.o bin/modhelp.o)

TaskObjs=$(patsubst bin/%,bin/$(RECODE)%,\
	bin/thread.o bin/dispatch.o bin/defsched.o bin/process.o\
	bin/schshare.o bin/mrhyde.o bin/ports.o bin/streams.o)
#bin/resource.o

kernelobjs=$(CoreObjs) $(DebugObjs) $(MemObjs) $(KoLibObjs) \
	$(KdsObjs) $(AutoObjs) $(TaskObjs)

# building executable files
all:  sos kernel modules
	@echo "all done"


kernel: kfiles kernel.kof src/kicker/kernel.elf
	@echo "Kernel built"

modules:
	@echo "Rebuilding modules"
	@$(MAKE) -C src/mods all
	@$(MAKE) -C disk all

kicker: kfiles src/kicker/kernel.elf modules
	@echo "rebuilding Kicker image"
	@$(MAKE) -C src/kicker all



# construction de l'image du Kernel
kernel.kof: bin/kernel.$(objextension) $(toolpath)/misc/$(objformat)2sfs$(EXE_SUFFIX)
	@echo "$(objformat)->sfs ..."
	@$(toolpath)/misc/$(objformat)2sfs bin/kernel.$(objextension) -o kernel.kof -dblevel 1

bin/kernel.$(objextension): kern$(OSTYPE).ld $(kernelobjs) $(AsmObjs)
	@echo "linking kernel ..."
# turns off page alignment (-n)
# strip all symbols (-s)
	@$(ld) -T kern$(OSTYPE).ld -o bin/kernel.$(objextension) -s -n $(kernelobjs) $(AsmObjs) -Map kernel.map

src/kicker/kernel.elf: $(kernelobjs) makefile
	@echo "pre-linking kernel (for kicker)..."
	@$(ld) -o $@ -i $(kernelobjs) -Map kkernel.map

bin/test.o: src/test/test.asm
	$(asm) $(kernelflags) $< -o bin/test.o

bin/floader.obj:src/sosflppy/loader.asm src/head/asm/global.ash \
		src/head/asm/enhance.ash src/head/asm/debug.ash \
		src/head/asm/cpu.inc src/head/asm/vregiste.ash \
		src/head/asm/process.ash src/head/asm/sos.ash \
		src/sosflppy/loader.ash src/sosflppy/sosdata.asm \
		src/sosflppy/gdt.inc src/sosflppy/sos32.asm \
		src/head/asm/sosapi.ash src/sosflppy/hosts/flat.asm 
	$(asm) -r
	$(asm) $(sosflopflags) $< -o bin/floader.obj $(sosdebugflags)

bin/loader.obj: src/init/loader.asm src/head/asm/global.ash \
		src/head/asm/enhance.ash src/head/asm/debug.ash \
		src/head/asm/cpu.inc src/head/asm/vregiste.ash \
		src/head/asm/process.ash src/head/asm/sos.ash \
		src/init/loader.ash src/init/sosdata.asm \
		src/init/gdt.inc src/init/sos32.asm \
		src/head/asm/sosapi.ash src/init/hosts/flat.asm \
		src/init/hosts/vcpi.asm
	$(asm) -r
	$(asm) $(sosflags) $< -o bin/loader.obj $(sosdebugflags)


# construction du kernel
kfiles:
	@echo "initiating kernel compilation ..."
	@$(MAKE) -C src init
	@echo "reading Interface scripts ..."
	@$(MAKE) -C src make-idl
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






