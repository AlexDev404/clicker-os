$(bin)/thread.o: thread.c ../../head/sys/global.h ../../head/sys/memops.h    ../../head/sys/ktypes.h ../../head/sys/debug.h ../../head/sys/error.h    ../../head/glocals.h ../../head/koLib/bitfield.h    ../../core/head/einstein.h ../../head/sys/process.h    ../../head/sys/mutex.h ../../head/koLib/share.h    ../../head/sys/thread.h ../../head/x86/tss.h    ../../head/koLib/avlnode.h ../../head/mem/memobj.h    ../../head/koLib/sets.h ../../head/koLib/setavl.h    ../../head/mem/momsg.h ../../head/x86/descrtbl.h    ../../head/mem/paging.h ../../head/x86/paging.h    ../../head/mem/stack.h ../../head/sys/kalloc.h ../../head/slang.h    ../../head/sys/kds.h ../../head/koLib/rwshare.h    ../../head/sys/naming.h ../../head/koLib/list.h    ../../head/mem/cellman.h ../../head/sys/krefs.h    ../../head/sys/kdsdef.h ../../head/sys/kvars.h ../../head/sys/sos.h 
	@echo 'making $@ . . .'
	@$(cc) $< -c -o $@ $(cflags)
thread.d: thread.c ../../head/sys/global.h ../../head/sys/memops.h    ../../head/sys/ktypes.h ../../head/sys/debug.h ../../head/sys/error.h    ../../head/glocals.h ../../head/koLib/bitfield.h    ../../core/head/einstein.h ../../head/sys/process.h    ../../head/sys/mutex.h ../../head/koLib/share.h    ../../head/sys/thread.h ../../head/x86/tss.h    ../../head/koLib/avlnode.h ../../head/mem/memobj.h    ../../head/koLib/sets.h ../../head/koLib/setavl.h    ../../head/mem/momsg.h ../../head/x86/descrtbl.h    ../../head/mem/paging.h ../../head/x86/paging.h    ../../head/mem/stack.h ../../head/sys/kalloc.h ../../head/slang.h    ../../head/sys/kds.h ../../head/koLib/rwshare.h    ../../head/sys/naming.h ../../head/koLib/list.h    ../../head/mem/cellman.h ../../head/sys/krefs.h    ../../head/sys/kdsdef.h ../../head/sys/kvars.h ../../head/sys/sos.h 
# checking dependencies again
	@echo "dependencies for $< -> $@"
	@$(cc) -M $< $(cflags) \
	 | $(filter2) "bin" $@ $(rulebody) >$@
	@$(cc) -M $< $(cflags) \
	 | $(filter) $(bin) $@ $(rulebody:.mak=.dep) >>$@
