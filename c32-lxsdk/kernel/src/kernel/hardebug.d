$(bin)/hardebug.o: hardebug.c ../head/sys/global.h ../head/sys/memops.h    ../head/sys/ktypes.h ../head/sys/debug.h ../head/sys/error.h    ../head/glocals.h ../head/koLib/bitfield.h ../head/sys/interrpt.h    ../head/sys/io.h ../head/sys/display.h ../head/x86/console.h    ../core/head/einstein.h ../head/sys/sos.h 
	@echo 'making $@ . . .'
	@$(cc) $< -c -o $@ $(cflags)
hardebug.d: hardebug.c ../head/sys/global.h ../head/sys/memops.h    ../head/sys/ktypes.h ../head/sys/debug.h ../head/sys/error.h    ../head/glocals.h ../head/koLib/bitfield.h ../head/sys/interrpt.h    ../head/sys/io.h ../head/sys/display.h ../head/x86/console.h    ../core/head/einstein.h ../head/sys/sos.h 
# checking dependencies again
	@echo "dependencies for $< -> $@"
	@$(cc) -M $< $(cflags) \
	 | $(filter2) "bin" $@ $(rulebody) >$@
	@$(cc) -M $< $(cflags) \
	 | $(filter) $(bin) $@ $(rulebody:.mak=.dep) >>$@
