$(bin)/config.o: config.asm ../head/asm/global.ash ../head/asm/enhance.ash      ../head/asm/debug.ash ../head/asm/cpu.inc ../head/asm/vregiste.ash      ../head/asm/process.ash ../head/asm/sos.ash head/kernel.ash ../head/asm/gdt.ash      head/einstein.ash 
	@echo 'making $@ . . .'
# making binary
	$(asm) -o $@ $< $(aflags)
config.d: config.asm ../head/asm/global.ash ../head/asm/enhance.ash      ../head/asm/debug.ash ../head/asm/cpu.inc ../head/asm/vregiste.ash      ../head/asm/process.ash ../head/asm/sos.ash head/kernel.ash ../head/asm/gdt.ash      head/einstein.ash 
# checking dependencies again
	@echo "dependencies for $< -> $@"
	@$(asm) -M $< $(aflags) \
	 | $(filter2) "bin" $@ $(rulebody) >$@
	@$(asm) -M $< $(aflags) \
	 | $(filter) $(bin) $@ $(rulebody:.mak=.dep) >>$@
