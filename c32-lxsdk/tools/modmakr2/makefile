include ../config.$(OSTYPE)
CC=gcc
OBJF=$(subst coff,__USING_COFF__, $(subst elf,__USING_ELF__, $(objformat)))
CFLAGS=-c -g -I head $(envcflags) -I $(srcpath)/src/head -D$(OBJF)

misc-objs=bin/debug.o bin/clp.o


all: misc modmaker$(EXE_SUFFIX) modview$(EXE_SUFFIX) cfrename$(EXE_SUFFIX)
	@ echo 'done'

misc:
	@ $(MAKE) -C misc all

bin/%.o: misc/%.c head/%.h
	@ $(MAKE) -C misc all

modmaker$(EXE_SUFFIX): modmaker.o init.o $(objformat)open.o cpp2kds.o $(misc-objs)
	$(CC) -o $@ modmaker.o init.o $(objformat)open.o cpp2kds.o $(misc-objs)

modview$(EXE_SUFFIX): modinfo.o $(misc-objs)
	$(CC) $< -o $@ $(misc-objs)

cfrename$(EXE_SUFFIX): cfrename.o $(misc-objs)
	$(CC) $< -o $@ $(misc-objs)

%.o : %.c head/*.h

clean:
	@ echo "cleaning modmaker directory with $(RM)"
	@ $(MAKE) -C misc clean
	@ -$(RM) modmaker$(EXE_SUFFIX) $(NOERROR)
	@ -$(RM) modview$(EXE_SUFFIX) $(NOERROR)
	@ -$(RM) cfrename$(EXE_SUFFIX) $(NOERROR)
	@ -$(RM) *.o  $(NOERROR)
	@ -$(RM) bin$(DIRSEP)*.o  $(NOERROR)
	@ $(CLEANUP) $(NOERROR)