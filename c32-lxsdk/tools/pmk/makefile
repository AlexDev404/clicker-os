include ../config.$(OSTYPE)
include ../makefile.$(OSTYPE)
OBJF=$(subst coff,__USING_COFF__, $(subst elf,__USING_ELF__, $(objformat)))
CFLAGS=-g -I head $(envcflags) -I $(srcpath)/src/head
outname=progmk$(EXE_SUFFIX)

all: misc $(outname) elfmk coffmk
	@ echo 'done'

coffmk: progmk.c init.o coffopen.o bin/*.o segv.o head/*.h
	$(cc) $< -o $@ init.o segv.o coffopen.o bin/*.o $(CFLAGS) -D__USING_COFF__

elfmk: progmk.c init.o elfopen.o bin/*.o segv.o head/*.h
	$(cc) $< -o $@ init.o segv.o elfopen.o bin/*.o $(CFLAGS) -D__USING_ELF__
$(outname): progmk.c init.o $(objformat)open.o bin/*.o segv.o head/*.h
	$(cc) $< -o $@ init.o segv.o $(objformat)open.o bin/*.o $(CFLAGS) -D$(OBJF)


coffopen.o: coffopen.c head/*.h
	$(cc) -c $< $(CFLAGS) -D__USING_COFF__

elfopen.o: elfopen.c head/*.h
	$(cc) -c $< $(CFLAGS) -D__USING_ELF__


segv.o:segv.c
	$(cc) -c $< $(CFLAGS)

misc:
	@ $(MAKE) -C misc all

bin/%.o:
	@ $(MAKE) -C misc all


examples: example.prg ex2.prg ex3.prg

%.prg: %.o
	coffmk -i $< -o $@

%.o: %.asm
	$(asm) -fcoff $< -o $@

ex3.prg: ex3a.o ex3b.o
	@ ld -n -i ex3a.o ex3b.o -o ex3.o -oformat coff-go32 -Tbss 0 -Tdata 0 -Ttext 0
	@ $(outname) --linked -i ex3.o -o $@


%.o : %.c head/*.h

clean:
	@ $(MAKE) -C misc clean
	@ -$(CLEANUP) $(NOERROR)
	@ -$(RM) $(outname) $(NOERROR)
	@ -$(RM) *.o $(NOERROR)
	@ -$(RM) bin$(DIRSEP)*.o $(NOERROR)
	@ -$(RM) *.prg $(NOERROR)