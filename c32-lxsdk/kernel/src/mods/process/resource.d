$(bin)/resource.o: resource.c ../../head/api/kernel.api    ../../head/sys/global.h ../../head/sys/memops.h    ../../head/sys/ktypes.h ../../head/sys/debug.h ../../head/sys/error.h    ../../head/glocals.h ../../head/koLib/bitfield.h    ../../head/sys/resource.h ../../head/sys/mutex.h    ../../head/sys/thread.h ../../head/x86/tss.h ../../head/sys/process.h    ../../head/koLib/share.h ../../head/koLib/avlnode.h    ../../head/slang.h ../../head/sys/kds.h ../../head/koLib/rwshare.h    ../../head/koLib/sets.h ../../head/sys/naming.h    ../../head/koLib/list.h ../../head/mem/cellman.h    ../../head/mem/memobj.h ../../head/koLib/setavl.h    ../../head/mem/momsg.h ../../head/sys/kalloc.h ../../head/sys/krefs.h    ../../head/sys/kdsdef.h 
	@echo 'making $@ . . .'
	@$(cc) $< -c -o $@ $(cflags)
resource.d: resource.c ../../head/api/kernel.api    ../../head/sys/global.h ../../head/sys/memops.h    ../../head/sys/ktypes.h ../../head/sys/debug.h ../../head/sys/error.h    ../../head/glocals.h ../../head/koLib/bitfield.h    ../../head/sys/resource.h ../../head/sys/mutex.h    ../../head/sys/thread.h ../../head/x86/tss.h ../../head/sys/process.h    ../../head/koLib/share.h ../../head/koLib/avlnode.h    ../../head/slang.h ../../head/sys/kds.h ../../head/koLib/rwshare.h    ../../head/koLib/sets.h ../../head/sys/naming.h    ../../head/koLib/list.h ../../head/mem/cellman.h    ../../head/mem/memobj.h ../../head/koLib/setavl.h    ../../head/mem/momsg.h ../../head/sys/kalloc.h ../../head/sys/krefs.h    ../../head/sys/kdsdef.h 
# checking dependencies again
	@echo "dependencies for $< -> $@"
	@$(cc) -M $< $(cflags) \
	 | $(filter2) "bin" $@ $(rulebody) >$@
	@$(cc) -M $< $(cflags) \
	 | $(filter) $(bin) $@ $(rulebody:.mak=.dep) >>$@
