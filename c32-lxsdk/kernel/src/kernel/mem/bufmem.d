$(bin)/bufmem.o: bufmem.c ../../head/sys/global.h ../../head/sys/memops.h    ../../head/sys/ktypes.h ../../head/sys/debug.h ../../head/sys/error.h    ../../head/glocals.h ../../head/koLib/bitfield.h    ../../head/sys/kalloc.h ../../head/mem/memmap.h    ../../head/sys/mutex.h ../../head/koLib/share.h 
	@echo 'making $@ . . .'
	@$(cc) $< -c -o $@ $(cflags)
bufmem.d: bufmem.c ../../head/sys/global.h ../../head/sys/memops.h    ../../head/sys/ktypes.h ../../head/sys/debug.h ../../head/sys/error.h    ../../head/glocals.h ../../head/koLib/bitfield.h    ../../head/sys/kalloc.h ../../head/mem/memmap.h    ../../head/sys/mutex.h ../../head/koLib/share.h 
# checking dependencies again
	@echo "dependencies for $< -> $@"
	@$(cc) -M $< $(cflags) \
	 | $(filter2) "bin" $@ $(rulebody) >$@
	@$(cc) -M $< $(cflags) \
	 | $(filter) $(bin) $@ $(rulebody:.mak=.dep) >>$@
