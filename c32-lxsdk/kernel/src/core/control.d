$(bin)/control.o: control.asm ../head/asm/global.ash ../head/asm/enhance.ash      ../head/asm/debug.ash ../head/asm/cpu.inc ../head/asm/vregiste.ash      ../head/asm/process.ash head/kernel.ash ../head/asm/gdt.ash ../head/asm/sos.ash      interrpt.inc 
	@echo 'making $@ . . .'
# making binary
	$(asm) -o $@ $< $(aflags)
control.d: control.asm ../head/asm/global.ash ../head/asm/enhance.ash      ../head/asm/debug.ash ../head/asm/cpu.inc ../head/asm/vregiste.ash      ../head/asm/process.ash head/kernel.ash ../head/asm/gdt.ash ../head/asm/sos.ash      interrpt.inc 
# checking dependencies again
	@echo "dependencies for $< -> $@"
	@$(asm) -M $< $(aflags) \
	 | $(filter2) "bin" $@ $(rulebody) >$@
	@$(asm) -M $< $(aflags) \
	 | $(filter) $(bin) $@ $(rulebody:.mak=.dep) >>$@
