/* invoke : ld -T kernel.ld -o kernel.kof -n -s */
/* OUTPUT_FORMAT("elf") */
ENTRY("init")
SECTIONS {
  . = SIZEOF_HEADERS;
  .text 0: {
	*(.text)
	*(.rodata*)
	. = ALIGN(0x1000);
  }
  .data (ADDR(.text) + SIZEOF(.text)) : {

	*(.data)
	. = ALIGN(0x1000);
  }
  .bss (ADDR(.data) + SIZEOF(.data)) : {
	*(.bss)
	*(COMMON)
  }
  /DISCARD/ : {
	*(.stab*)
	*(.note*)
	
  }
}
