	@echo 'making $@ . . .'
# making binary
	$(asm) -o $@ $< $(aflags)
