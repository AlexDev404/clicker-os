ENTRY (_loader)
/*
# the .init section contains everything that can be discarded
# after initialization has been succesfull. A minimum of 16K
# for the initialization stack is preserved.

# the SOS section contains parts that of kicker code that should
# remain resident after kernel is initialized.

# the .core section contains parts of the kernel that need to be
# present in memory at any time (e.g. the microkernel proper)

# the .systext and .sysdata sections contain parts of the kernel
# that shall be in the initial process only.

# the image is padded (using .bss) to take at least 4MB and the
# 'system' features of the microkernel goes straight after this
# Since modules are loaded _after_ the kernel, it means we no
# longer have to stand the SFS image lying in the 'microkernel'
# area.
*/
SECTIONS
{
    . = 0x00100000;
__start_image = .;
__start_init = .;
    .init ALIGN(0x1000):
    {
	*.o(kickdata)
        *.o(.text)
	*.o(.rodata*)
	kernel.elf(.init)
	kernel.elf(.initdata*)
    }
__end_init = .;
. = . + 0x4000;
    .SOS ALIGN(0x1000):
    {
__start_core = .;
__stack_bottom = __start_core - 4;
  	*(SOS32)
    }
    .core :
    {
	kernel.elf(.text)
	kernel.elf(.rodata)
    }
    .data :
    {
	*.o(.data*)
	kernel.elf(.data*)
    }	
__end_core = .;



    .bss ALIGN(0x1000):
    {
__start_bss = .;
        *(COMMON)
        *(.bss)
	. = ALIGN(4096);
__end_bss = .;
    }


. = 0x00800000;
__start_system = .;
    .system :
    {
       LONG(0x1337c0de);
       LONG(0x1337c0de);
       LONG(0x1337c0de);
       LONG(0x1337c0de);
       kernel.elf(.systext)
       kernel.elf(.sysrodata*)
       kernel.elf(.sysdata)
	. = ALIGN(65536);
       LONG(0xcafebabe);
    }
__end_system = .;
__end_image = .;
}