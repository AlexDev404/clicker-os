$(bin)/init.o: init.c ../head/sys/global.h ../head/sys/memops.h    ../head/sys/ktypes.h ../head/sys/debug.h ../head/sys/error.h    ../head/glocals.h ../head/koLib/bitfield.h ../head/sys/showinfo.h    ../head/sys/display.h ../head/x86/console.h ../head/sys/interrpt.h    ../head/sys/io.h ../head/x86/scancode.h ../head/mem/lostzone.h    ../head/sys/sos.h ../core/head/einstein.h ../head/x86/descrtbl.h    ../head/sys/thread.h ../head/x86/tss.h ../head/sys/process.h    ../head/sys/mutex.h ../head/koLib/share.h ../head/koLib/avlnode.h    ../head/mem/paging.h ../head/x86/paging.h ../head/mem/memobj.h    ../head/koLib/sets.h ../head/koLib/setavl.h ../head/mem/momsg.h 
	@echo 'making $@ . . .'
	@$(cc) $< -c -o $@ $(cflags)
init.d: init.c ../head/sys/global.h ../head/sys/memops.h    ../head/sys/ktypes.h ../head/sys/debug.h ../head/sys/error.h    ../head/glocals.h ../head/koLib/bitfield.h ../head/sys/showinfo.h    ../head/sys/display.h ../head/x86/console.h ../head/sys/interrpt.h    ../head/sys/io.h ../head/x86/scancode.h ../head/mem/lostzone.h    ../head/sys/sos.h ../core/head/einstein.h ../head/x86/descrtbl.h    ../head/sys/thread.h ../head/x86/tss.h ../head/sys/process.h    ../head/sys/mutex.h ../head/koLib/share.h ../head/koLib/avlnode.h    ../head/mem/paging.h ../head/x86/paging.h ../head/mem/memobj.h    ../head/koLib/sets.h ../head/koLib/setavl.h ../head/mem/momsg.h 
# checking dependencies again
	@echo "dependencies for $< -> $@"
	@$(cc) -M $< $(cflags) \
	 | $(filter2) "bin" $@ $(rulebody) >$@
	@$(cc) -M $< $(cflags) \
	 | $(filter) $(bin) $@ $(rulebody:.mak=.dep) >>$@
