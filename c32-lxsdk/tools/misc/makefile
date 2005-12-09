include ../config.$(OSTYPE)
if=if exist
rm=del
bin=dosbin
CFLAGS=-I head -I$(include-path)/ -g -L$(lib-path)/
tools=$(objformat)2sfs$(EXE_SUFFIX) image$(EXE_SUFFIX) depfiltr$(EXE_SUFFIX) dpfiltr2$(EXE_SUFFIX) symfiltr$(EXE_SUFFIX) \
	mkinit$(EXE_SUFFIX) slangflt$(EXE_SUFFIX) verfltr$(EXE_SUFFIX) modlist$(EXE_SUFFIX) dosmkall$(EXE_SUFFIX)

all:	$(tools) debug.o

	@echo done.

elf2sfs$(EXE_SUFFIX):	$(bin)/debug.o $(bin)/clp.o elf2sfs.c
	@echo making elf2sfs . . .
	@$(cc) $(bin)/*.o elf2sfs.c $(CFLAGS) -o $@

coff2sfs$(EXE_SUFFIX):	$(bin)/debug.o $(bin)/clp.o coff2sfs.c
	@echo making coff2sfs . . .
	@$(cc) $(bin)/*.o coff2sfs.c $(CFLAGS) -o $@

image$(EXE_SUFFIX): $(bin)/debug.o $(bin)/clp.o image.c
	@echo making image . . .
	@$(cc) $(bin)/*.o image.c $(CFLAGS) -o $@

modlist$(EXE_SUFFIX): $(bin)/debug.o $(bin)/clp.o modlist.c
	@echo making modlist.c . . .
	@$(cc) $(bin)/*.o modlist.c $(CFLAGS) -o $@
#*/
%$(EXE_SUFFIX): %.c
	@echo "making $@ . . ."
	@$(cc) -o $@ $< $(CFLAGS)

#dpfiltr2.exe: dpfiltr2.c
#	@echo making dpfiltr2 . . .
#	@$(cc) -o $@ $< $(CFLAGS)

#symfiltr.exe: symfiltr.c
#	@echo making symfiltr . . .
#	@$(cc) -o $@ $< $(CFLAGS)

#verfltr.exe: verfltr.c
#	@echo making verfltr . . .
#	@$(cc) -o $@ $< $(CFLAGS)

#mkinit.exe: mkinit.c
#	@echo making initlftr . . .
#	@$(cc) -o $@ $< $(CFLAGS)

#slangflt.exe: slangflt.c
#	@echo 'making slangflt . . .'
#	@$(cc) -o $@ $< $(CFLAGS)

$(bin)/%.o: misc/%.c
	@echo building $< . . .
	@$(cc) -c $(CFLAGS) -o $@ $<

include makeclin.$(OSTYPE)
