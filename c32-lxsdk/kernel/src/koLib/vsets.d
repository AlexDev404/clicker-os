$(bin)/vsets.o: vsets.c ../head/sys/global.h ../head/sys/memops.h    ../head/sys/ktypes.h ../head/sys/debug.h ../head/sys/error.h    ../head/glocals.h ../head/koLib/bitfield.h ../head/koLib/sets.h    ../head/sys/kalloc.h ../head/koLib/cursor.h ../head/sys/naming.h 
	@echo 'making $@ . . .'
	@$(cc) $< -c -o $@ $(cflags)
vsets.d: vsets.c ../head/sys/global.h ../head/sys/memops.h    ../head/sys/ktypes.h ../head/sys/debug.h ../head/sys/error.h    ../head/glocals.h ../head/koLib/bitfield.h ../head/koLib/sets.h    ../head/sys/kalloc.h ../head/koLib/cursor.h ../head/sys/naming.h 
# checking dependencies again
	@echo "dependencies for $< -> $@"
	@$(cc) -M $< $(cflags) \
	 | $(filter2) "bin" $@ $(rulebody) >$@
	@$(cc) -M $< $(cflags) \
	 | $(filter) $(bin) $@ $(rulebody:.mak=.dep) >>$@
