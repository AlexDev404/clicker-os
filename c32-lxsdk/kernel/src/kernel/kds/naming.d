$(bin)/naming.o: naming.c ../../head/sys/global.h ../../head/sys/memops.h    ../../head/sys/ktypes.h ../../head/sys/debug.h ../../head/sys/error.h    ../../head/glocals.h ../../head/koLib/bitfield.h    ../../head/sys/naming.h ../../head/koLib/sets.h    ../../head/sys/kdsobj.h ../../head/sys/kds.h    ../../head/koLib/rwshare.h ../../head/koLib/share.h    ../../head/sys/mutex.h ../../head/koLib/list.h    ../../head/mem/cellman.h ../../head/mem/memobj.h    ../../head/koLib/setavl.h ../../head/koLib/avlnode.h    ../../head/mem/momsg.h ../../head/sys/kalloc.h ../../head/sys/krefs.h    ../../head/sys/kdsdef.h namehelp.c ../../head/koLib/strbuff.h    ../../head/koLib/setBtree.h ../../head/koLib/cursor.h    ../tests/kdstest.c ../../head/version.h 
	@echo 'making $@ . . .'
	@$(cc) $< -c -o $@ $(cflags)
naming.d: naming.c ../../head/sys/global.h ../../head/sys/memops.h    ../../head/sys/ktypes.h ../../head/sys/debug.h ../../head/sys/error.h    ../../head/glocals.h ../../head/koLib/bitfield.h    ../../head/sys/naming.h ../../head/koLib/sets.h    ../../head/sys/kdsobj.h ../../head/sys/kds.h    ../../head/koLib/rwshare.h ../../head/koLib/share.h    ../../head/sys/mutex.h ../../head/koLib/list.h    ../../head/mem/cellman.h ../../head/mem/memobj.h    ../../head/koLib/setavl.h ../../head/koLib/avlnode.h    ../../head/mem/momsg.h ../../head/sys/kalloc.h ../../head/sys/krefs.h    ../../head/sys/kdsdef.h namehelp.c ../../head/koLib/strbuff.h    ../../head/koLib/setBtree.h ../../head/koLib/cursor.h    ../tests/kdstest.c ../../head/version.h 
# checking dependencies again
	@echo "dependencies for $< -> $@"
	@$(cc) -M $< $(cflags) \
	 | $(filter2) "bin" $@ $(rulebody) >$@
	@$(cc) -M $< $(cflags) \
	 | $(filter) $(bin) $@ $(rulebody:.mak=.dep) >>$@
