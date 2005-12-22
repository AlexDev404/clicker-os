ENTRY (_loader)

SECTIONS
{
    . = 0x00100000;
__start_image = .;
__start_init = .;
    .init ALIGN(0x1000):
    {
	*(kickdata)
        *(.text)
	*(.rodata*)
    }
__end_init = .;
    . = 0x00108000;
__stack_bottom = .;
__start_core = .;
    .SOS ALIGN(0x1000):
    {
  	*(SOS32)
    }
    .data :
    {
	*(.data*)
    }	
__end_core = .;

    .bss ALIGN(0x1000):
    {
__start_bss = .;
        *(COMMON)
        *(.bss)
__end_bss = .;
    }
__end_image = .;
}