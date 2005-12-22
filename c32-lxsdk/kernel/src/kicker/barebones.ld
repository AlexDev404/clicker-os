ENTRY (_loader)

SECTIONS
{
    . = 0x00100000;
__start_image = .;
__start_init = .;
    .init :
    {
        *(.text)
	*(.rodata*)
	*(kickdata)
    }
__end_init = .;
__start_core = .;
    .SOS :
    {
  	*(SOS32)
    }
    .data :
    {
	*(.data*)
    }	
__end_core = .;

    .bss :
    {
__start_bss = .;
        *(COMMON)
        *(.bss)
__end_bss = .;
    }
__end_image = .;
}