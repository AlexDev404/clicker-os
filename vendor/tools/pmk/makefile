include ../config.$(OSTYPE)
CC=gcc
CFLAGS=-g -I head $(envcflags) -I $(srcpath)/src/head

all: misc progmk.exe
	@ echo 'done'

progmk.linux: progmk.o init.o coffopen.o bin/*.o 
	$(CC) $< -o $@ init.o coffopen.o bin/*.o $(CFLAGS)

misc:
	@ $(MAKE) -C misc all

bin/%.o:
	@ $(MAKE) -C misc all

progmk.exe: progmk.o init.o coffopen.o bin/*.o
	$(CC) $< -o $@ init.o coffopen.o bin/*.o $(CFLAGS)

examples: example.prg ex2.prg ex3.prg

%.prg: %.o
	@ progmk -i $< -o $@

%.o: %.asm
	$(asm) -fcoff $< -o $@

ex3.prg: ex3a.o ex3b.o
	@ ld -n -i ex3a.o ex3b.o -o ex3.o -oformat coff-go32 -Tbss 0 -Tdata 0 -Ttext 0
	@ progmk --linked -i ex3.o -o $@


%.o : %.c head/*.h

clean:
	@ $(MAKE) -C misc clean
	@ -$(CLEANUP)
	@ -$(RM) *.o $(NOERR)
	@ -$(RM) bin/*.o
	@ -$(RM) *.prg $(NOERR)