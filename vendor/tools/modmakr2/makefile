CC=gcc
CFLAGS=-g -I head/

all: misc modmaker modview cfrename
	@ echo 'done'

misc:
	@ $(MAKE) -C misc all

bin/%.o:
	@ $(MAKE) -C misc all

modmaker: modmaker.o init.o coffopen.o cpp2kds.o bin/*.o
	$(CC) -o $@ $? $(CFLAGS)

modview: modinfo.o bin/*.o
	$(CC) $< -o $@ bin/*.o $(CFLAGS)

cfrename: cfrename.o bin/*.o
	$(CC) $< -o $@ bin/*.o $(CFLAGS)

%.o : %.c head/*.h

clean:
	@ $(MAKE) -C misc clean
	@ -$(RM) *~ 2>/dev/null
	@ -$(RM) *.o 2>/dev/null
	@ -$(RM) bin/*.o
	
distclean: clean
	@ -$(RM) modmaker modview cfrename
