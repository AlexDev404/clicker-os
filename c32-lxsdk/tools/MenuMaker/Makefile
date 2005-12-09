cc=gcc
cflags=-I misc -g


objs=bin/mmaker.o
xem=bin/xemacs-show.o
misc=misc/debug.o misc/debuglib.o

all:	$(objs) $(misc) $(xem)
	@$(cc) -o mmaker $(objs) $(misc)
	@$(cc) -o xemacs-show $(xem) $(misc)

bin/%.o: %.c *.h
	@echo 'making $<'
	@$(cc) -c $(cflags) -o $@ $<

misc/%.o: misc/%.c misc/*.h
	@echo 'making $<'
	@$(cc) -c $(cflags) -o $@ $<

clean:
	@rm *~ 2>/dev/nul
	@rm *.o 2>/dev/nul
	@rm misc/*.o 2>/dev/nul

folder:
	@ls -l | ./foldid >FOLDER.ID
	@$(MAKE) -C misc folder

install:
	@cd ~/bin ; cp ~/work/MenuMaker/mmaker .
