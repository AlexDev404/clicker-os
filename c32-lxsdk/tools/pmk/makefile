include ../config.$(OSTYPE)
include ../makefile.$(OSTYPE)
CC=gcc
CFLAGS=-g -I head $(envcflags) -I $(srcpath)/src/head
outname=progmk$(EXE_SUFFIX)

all: misc $(outname)
	@ echo 'done'

progmk.linux: progmk.o init.o coffopen.o bin/*.o 
	$(CC) $< -o $@ init.o coffopen.o bin/*.o $(CFLAGS)

misc:
	@ $(MAKE) -C misc all

bin/%.o:
	@ $(MAKE) -C misc all

$(outname): progmk.o init.o coffopen.o bin/*.o
	$(CC) $< -o $@ init.o coffopen.o bin/*.o $(CFLAGS)

examples: example.prg ex2.prg ex3.prg

%.prg: %.o
	@ progmk -i $< -o $@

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