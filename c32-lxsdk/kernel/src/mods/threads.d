$(bin)/threads.o: ../../threads.c                                          ../../../head/sys/global.h ../../../head/sys/memops.h    ../../../head/sys/ktypes.h ../../../head/sys/debug.h    ../../../head/sys/error.h ../../../head/glocals.h    ../../../head/koLib/bitfield.h ../../../head/slang.h    ../../../head/sys/kds.h ../../../head/koLib/rwshare.h    ../../../head/koLib/share.h ../../../head/sys/mutex.h    ../../../head/koLib/sets.h ../../../head/sys/naming.h    ../../../head/koLib/list.h ../../../head/mem/cellman.h    ../../../head/mem/memobj.h ../../../head/koLib/setavl.h    ../../../head/koLib/avlnode.h ../../../head/mem/momsg.h    ../../../head/sys/kalloc.h ../../../head/sys/krefs.h    ../../../head/sys/kdsdef.h 
	@echo 'making $@ . . .'
	@$(cc) $< -c -o $@ $(cflags)
../../threads.d: ../../threads.c                                          ../../../head/sys/global.h ../../../head/sys/memops.h    ../../../head/sys/ktypes.h ../../../head/sys/debug.h    ../../../head/sys/error.h ../../../head/glocals.h    ../../../head/koLib/bitfield.h ../../../head/slang.h    ../../../head/sys/kds.h ../../../head/koLib/rwshare.h    ../../../head/koLib/share.h ../../../head/sys/mutex.h    ../../../head/koLib/sets.h ../../../head/sys/naming.h    ../../../head/koLib/list.h ../../../head/mem/cellman.h    ../../../head/mem/memobj.h ../../../head/koLib/setavl.h    ../../../head/koLib/avlnode.h ../../../head/mem/momsg.h    ../../../head/sys/kalloc.h ../../../head/sys/krefs.h    ../../../head/sys/kdsdef.h 
# checking dependencies again
	@echo "dependencies for $< -> $@"
	@$(cc) -M $< $(cflags) \
	 | $(filter2) "bin" $@ $(rulebody) >$@
	@$(cc) -M $< $(cflags) \
	 | $(filter) $(bin) $@ $(rulebody:.mak=.dep) >>$@
