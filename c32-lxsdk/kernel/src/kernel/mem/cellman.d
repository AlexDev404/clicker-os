$(bin)/cellman.o: cellman.c ../../head/sys/global.h ../../head/sys/memops.h    ../../head/sys/ktypes.h ../../head/sys/debug.h ../../head/sys/error.h    ../../head/glocals.h ../../head/koLib/bitfield.h    ../../head/mem/cellman.h ../../head/mem/memobj.h    ../../head/sys/mutex.h ../../head/koLib/sets.h    ../../head/koLib/setavl.h ../../head/koLib/avlnode.h    ../../head/mem/momsg.h ../../head/sys/kalloc.h ../../head/sys/krefs.h    ../../core/head/einstein.h ../../head/sys/display.h    ../../head/x86/console.h 
	@echo 'making $@ . . .'
	@$(cc) $< -c -o $@ $(cflags)
cellman.d: cellman.c ../../head/sys/global.h ../../head/sys/memops.h    ../../head/sys/ktypes.h ../../head/sys/debug.h ../../head/sys/error.h    ../../head/glocals.h ../../head/koLib/bitfield.h    ../../head/mem/cellman.h ../../head/mem/memobj.h    ../../head/sys/mutex.h ../../head/koLib/sets.h    ../../head/koLib/setavl.h ../../head/koLib/avlnode.h    ../../head/mem/momsg.h ../../head/sys/kalloc.h ../../head/sys/krefs.h    ../../core/head/einstein.h ../../head/sys/display.h    ../../head/x86/console.h 
# checking dependencies again
	@echo "dependencies for $< -> $@"
	@$(cc) -M $< $(cflags) \
	 | $(filter2) "bin" $@ $(rulebody) >$@
	@$(cc) -M $< $(cflags) \
	 | $(filter) $(bin) $@ $(rulebody:.mak=.dep) >>$@
