$(bin)/kernel.o: kernel.asm ../head/asm/global.ash ../head/asm/enhance.ash      ../head/asm/debug.ash ../head/asm/cpu.inc ../head/asm/vregiste.ash      ../head/asm/process.ash head/kernel.ash ../head/asm/gdt.ash head/einstein.ash      ../head/asm/sos.ash 
	@echo 'making $@ . . .'
# making binary
	$(asm) -o $@ $< $(aflags)
kernel.d: kernel.asm ../head/asm/global.ash ../head/asm/enhance.ash      ../head/asm/debug.ash ../head/asm/cpu.inc ../head/asm/vregiste.ash      ../head/asm/process.ash head/kernel.ash ../head/asm/gdt.ash head/einstein.ash      ../head/asm/sos.ash 
# checking dependencies again
	@echo "dependencies for $< -> $@"
	@$(asm) -M $< $(aflags) \
	 | $(filter2) "bin" $@ $(rulebody) >$@
	@$(asm) -M $< $(aflags) \
	 | $(filter) $(bin) $@ $(rulebody:.mak=.dep) >>$@
