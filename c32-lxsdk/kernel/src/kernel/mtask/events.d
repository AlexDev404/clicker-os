$(bin)/events.o: events.c ../../head/sys/global.h ../../head/sys/memops.h    ../../head/sys/ktypes.h ../../head/sys/debug.h ../../head/sys/error.h    ../../head/glocals.h ../../head/koLib/bitfield.h    ../../head/sys/kalloc.h ../../head/sys/thread.h ../../head/x86/tss.h    ../../head/sys/process.h ../../head/sys/mutex.h    ../../head/koLib/share.h ../../head/koLib/avlnode.h    ../../head/sys/events.h 
	@echo 'making $@ . . .'
	@$(cc) $< -c -o $@ $(cflags)
events.d: events.c ../../head/sys/global.h ../../head/sys/memops.h    ../../head/sys/ktypes.h ../../head/sys/debug.h ../../head/sys/error.h    ../../head/glocals.h ../../head/koLib/bitfield.h    ../../head/sys/kalloc.h ../../head/sys/thread.h ../../head/x86/tss.h    ../../head/sys/process.h ../../head/sys/mutex.h    ../../head/koLib/share.h ../../head/koLib/avlnode.h    ../../head/sys/events.h 
# checking dependencies again
	@echo "dependencies for $< -> $@"
	@$(cc) -M $< $(cflags) \
	 | $(filter2) "bin" $@ $(rulebody) >$@
	@$(cc) -M $< $(cflags) \
	 | $(filter) $(bin) $@ $(rulebody:.mak=.dep) >>$@
