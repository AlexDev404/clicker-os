bin=bin
cc=gcc
cflags=-I head -g
#-Ig:/djgpp/include -Lg:/djgpp/lib
up=.
all:     $(up)/depfiltr $(up)/dpfiltr2 $(up)/symfiltr $(up)/coff2sfs \
	 $(up)/image $(up)/mkinit $(up)/slangflt $(up)/modlist
	@echo "done."

$(up)/coff2sfs:	$(bin)/debug.o $(bin)/clp.o coff2sfs.c
	@echo "making coff2sfs ..."
	@$(cc) $(bin)/*.o coff2sfs.c $(cflags) -o $@

$(up)/image: $(bin)/debug.o $(bin)/clp.o image.c
	@echo "making image ..."
	@$(cc) $(bin)/*.o image.c $(cflags) -o $@

$(up)/modlist: $(bin)/debug.o $(bin)/clp.o modlist.c
	@echo "making modlist ..."
	@$(cc) $(bin)/*.o modlist.c $(cflags) -o $@


$(up)/depfiltr: depfiltr.c
	@echo "making depfiltr ..."
	@$(cc) -o $@ $< $(cflags)

$(up)/dpfiltr2: dpfiltr2.c
	@echo "making dpfiltr2 ..."
	@$(cc) -o $@ $< $(cflags)

$(up)/symfiltr: symfiltr.c
	@echo "making symfiltr ..."
	@$(cc) -o $@ $< $(cflags)

$(up)/mkinit: mkinit.c
	@echo "making initfltr ..."
	@$(cc) -o $@ $< $(cflags)

$(up)/slangflt: slangflt.c
	@echo "making slangflt ..."
	@$(cc) -o $@ $< $(cflags)

$(bin)/%.o: misc/%.c
	@echo "building $< ..."
	@$(cc) -c $(cflags) -o $@ $<

clean:
	@echo Cleaning . . .
	@-$(RM) $(bin)/*.o 2>/dev/null
	@-$(RM) image/*~ 2>/dev/null
	@-$(RM) depfiltr/*~ 2>/dev/null
	@-$(RM) cofmaker/*~ 2>/dev/null
	@-$(RM) misc/*~ 2>/dev/null
	@-$(RM) head/*~ 2>/dev/null
