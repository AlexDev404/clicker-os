$(bin)/paging.o: paging.c ../../head/sys/global.h ../../head/sys/memops.h    ../../head/sys/ktypes.h ../../head/sys/debug.h ../../head/sys/error.h    ../../head/glocals.h ../../head/koLib/bitfield.h    ../../head/mem/paging.h ../../head/x86/paging.h    ../../head/mem/memobj.h ../../head/sys/mutex.h    ../../head/koLib/sets.h ../../head/koLib/setavl.h    ../../head/koLib/avlnode.h ../../head/mem/momsg.h    ../../head/sys/thread.h ../../head/x86/tss.h ../../head/sys/process.h    ../../head/koLib/share.h ../../head/sys/kalloc.h    ../../head/sys/display.h ../../head/x86/console.h    ../../head/sys/interrpt.h ../../head/sys/io.h ../../head/mem/memmap.h    ../../core/head/einstein.h ../../head/sys/sos.h pghelper.c 
	@echo 'making $@ . . .'
	@$(cc) $< -c -o $@ $(cflags)
paging.d: paging.c ../../head/sys/global.h ../../head/sys/memops.h    ../../head/sys/ktypes.h ../../head/sys/debug.h ../../head/sys/error.h    ../../head/glocals.h ../../head/koLib/bitfield.h    ../../head/mem/paging.h ../../head/x86/paging.h    ../../head/mem/memobj.h ../../head/sys/mutex.h    ../../head/koLib/sets.h ../../head/koLib/setavl.h    ../../head/koLib/avlnode.h ../../head/mem/momsg.h    ../../head/sys/thread.h ../../head/x86/tss.h ../../head/sys/process.h    ../../head/koLib/share.h ../../head/sys/kalloc.h    ../../head/sys/display.h ../../head/x86/console.h    ../../head/sys/interrpt.h ../../head/sys/io.h ../../head/mem/memmap.h    ../../core/head/einstein.h ../../head/sys/sos.h pghelper.c 
# checking dependencies again
	@echo "dependencies for $< -> $@"
	@$(cc) -M $< $(cflags) \
	 | $(filter2) "bin" $@ $(rulebody) >$@
	@$(cc) -M $< $(cflags) \
	 | $(filter) $(bin) $@ $(rulebody:.mak=.dep) >>$@
