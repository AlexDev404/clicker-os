$(bin)/selector.o: selector.c ../../head/sys/global.h ../../head/sys/memops.h    ../../head/sys/ktypes.h ../../head/sys/debug.h ../../head/sys/error.h    ../../head/glocals.h ../../head/koLib/bitfield.h ../../head/slang.h    ../../head/sys/kds.h ../../head/koLib/rwshare.h    ../../head/koLib/share.h ../../head/sys/mutex.h    ../../head/koLib/sets.h ../../head/sys/naming.h    ../../head/koLib/list.h ../../head/mem/cellman.h    ../../head/mem/memobj.h ../../head/koLib/setavl.h    ../../head/koLib/avlnode.h ../../head/mem/momsg.h    ../../head/sys/kalloc.h ../../head/sys/krefs.h    ../../head/sys/kdsdef.h ../../core/head/einstein.h    ../../head/x86/descrtbl.h ../../head/sys/thread.h    ../../head/x86/tss.h ../../head/sys/process.h ../../head/mem/paging.h    ../../head/x86/paging.h ../../head/sys/args.h    ../../head/sys/interrpt.h ../../head/sys/io.h 
	@echo 'making $@ . . .'
	@$(cc) $< -c -o $@ $(cflags)
selector.d: selector.c ../../head/sys/global.h ../../head/sys/memops.h    ../../head/sys/ktypes.h ../../head/sys/debug.h ../../head/sys/error.h    ../../head/glocals.h ../../head/koLib/bitfield.h ../../head/slang.h    ../../head/sys/kds.h ../../head/koLib/rwshare.h    ../../head/koLib/share.h ../../head/sys/mutex.h    ../../head/koLib/sets.h ../../head/sys/naming.h    ../../head/koLib/list.h ../../head/mem/cellman.h    ../../head/mem/memobj.h ../../head/koLib/setavl.h    ../../head/koLib/avlnode.h ../../head/mem/momsg.h    ../../head/sys/kalloc.h ../../head/sys/krefs.h    ../../head/sys/kdsdef.h ../../core/head/einstein.h    ../../head/x86/descrtbl.h ../../head/sys/thread.h    ../../head/x86/tss.h ../../head/sys/process.h ../../head/mem/paging.h    ../../head/x86/paging.h ../../head/sys/args.h    ../../head/sys/interrpt.h ../../head/sys/io.h 
# checking dependencies again
	@echo "dependencies for $< -> $@"
	@$(cc) -M $< $(cflags) \
	 | $(filter2) "bin" $@ $(rulebody) >$@
	@$(cc) -M $< $(cflags) \
	 | $(filter) $(bin) $@ $(rulebody:.mak=.dep) >>$@
