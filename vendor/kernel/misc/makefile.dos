include ../config.$(OSTYPE)
if=if exist
rm=del
bin=dosbin
CC=gcc
CFLAGS=-I head -I$(include-path)/ -g -L$(lib-path)/

all:    coff2sfs.exe image.exe depfiltr.exe dpfiltr2.exe symfiltr.exe \
	mkinit.exe slangflt.exe verfltr.exe modlist.exe dosmkall.exe
	@echo done.

coff2sfs.exe:	$(bin)/debug.o $(bin)/clp.o coff2sfs.c
	@echo making coff2sfs . . .
	@$(CC) $(bin)/*.o coff2sfs.c $(CFLAGS) -o $@

image.exe: $(bin)/debug.o $(bin)/clp.o image.c
	@echo making image . . .
	@$(CC) $(bin)/*.o image.c $(CFLAGS) -o $@

modlist.exe: $(bin)/debug.o $(bin)/clp.o modlist.c
	@echo making modlist.c . . .
	@$(CC) $(bin)/*.o modlist.c $(CFLAGS) -o $@
#*/
%.exe: %.c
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

clean:
	@echo Cleaning . . .
	@$(if) $(bin)\*.o $(rm) $(bin)\*.o
	@$(if) *.exe $(rm) *.exe
	@$(if) image\*.?~ $(rm) image\*.?~
	@$(if) depfiltr\*.?~ $(rm) depfiltr\*.?~
	@$(if) cofmaker\*.?~ $(rm) cofmaker\*.?~
	@$(if) misc\*.?~ $(rm) misc\*.?~
	@$(if) head\*.?~ $(rm) head\*.?~