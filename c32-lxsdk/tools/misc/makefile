include ../config.$(OSTYPE)
if=if exist
rm=del
bin=dosbin
CC=gcc
CFLAGS=-I head -I$(include-path)/ -g -L$(lib-path)/
tools=coff2sfs$(EXE_SUFFIX) image$(EXE_SUFFIX) depfiltr$(EXE_SUFFIX) dpfiltr2$(EXE_SUFFIX) symfiltr$(EXE_SUFFIX) \
	mkinit$(EXE_SUFFIX) slangflt$(EXE_SUFFIX) verfltr$(EXE_SUFFIX) modlist$(EXE_SUFFIX) dosmkall$(EXE_SUFFIX) elf2sfs$(EXE_SUFFIX)

all:	$(tools)

	@echo done.

elf2sfs$(EXE_SUFFIX):	$(bin)/debug.o $(bin)/clp.o elf2sfs.c
	@echo making elf2sfs . . .
	@$(CC) $(bin)/*.o elf2sfs.c $(CFLAGS) -o $@

coff2sfs$(EXE_SUFFIX):	$(bin)/debug.o $(bin)/clp.o coff2sfs.c
	@echo making coff2sfs . . .
	@$(CC) $(bin)/*.o coff2sfs.c $(CFLAGS) -o $@

image$(EXE_SUFFIX): $(bin)/debug.o $(bin)/clp.o image.c
	@echo making image . . .
	@$(CC) $(bin)/*.o image.c $(CFLAGS) -o $@

modlist$(EXE_SUFFIX): $(bin)/debug.o $(bin)/clp.o modlist.c
	@echo making modlist.c . . .
	@$(CC) $(bin)/*.o modlist.c $(CFLAGS) -o $@
#*/
%$(EXE_SUFFIX): %.c
	@echo "making $@ . . ."
	@$(CC) -o $@ $< $(CFLAGS)

#dpfiltr2.exe: dpfiltr2.c
#	@echo making dpfiltr2 . . .
#	@$(CC) -o $@ $< $(CFLAGS)

#symfiltr.exe: symfiltr.c
#	@echo making symfiltr . . .
#	@$(CC) -o $@ $< $(CFLAGS)

#verfltr.exe: verfltr.c
#	@echo making verfltr . . .
#	@$(CC) -o $@ $< $(CFLAGS)

#mkinit.exe: mkinit.c
#	@echo making initlftr . . .
#	@$(CC) -o $@ $< $(CFLAGS)

#slangflt.exe: slangflt.c
#	@echo 'making slangflt . . .'
#	@$(CC) -o $@ $< $(CFLAGS)

$(bin)/%.o: misc/%.c
	@echo building $< . . .
	@$(CC) -c $(CFLAGS) -o $@ $<

include makeclin.$(OSTYPE)
