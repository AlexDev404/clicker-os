$(bin)/messages.o: messages.c 
	@echo 'making $@ . . .'
	@$(cc) $< -c -o $@ $(cflags)
messages.d: messages.c 
# checking dependencies again
	@echo "dependencies for $< -> $@"
	@$(cc) -M $< $(cflags) \
	 | $(filter2) "bin" $@ $(rulebody) >$@
	@$(cc) -M $< $(cflags) \
	 | $(filter) $(bin) $@ $(rulebody:.mak=.dep) >>$@
