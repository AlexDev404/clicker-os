/* invoke : ld -T kernel.ld -o kernel.kof -n -s */
/* OUTPUT_FORMAT("elf") */
ENTRY("moduleLinkInfos")
SECTIONS {
  . = SIZEOF_HEADERS;
  .text 0: {
	*(.text)
	*(.rodata*)
	. = ALIGN(0x10);
  }
  .data (ADDR(.text) + SIZEOF(.text)) : {

	*(.data)
	. = ALIGN(0x10);
  }
  .bss (ADDR(.data) + SIZEOF(.data)) : {
	*(.bss)
	*(COMMON)
	. = ALIGN(0x04);
  }
  .link(ADDR(.bss) + SIZEOF(.bss)) : {
	C32_MODULE_TRAILER = .;
	.exports.o(.link)
	.exports.o(.strs)
	. = ALIGN(0x04);
  }
  /DISCARD/ : {
	*(.stab)
	*(.stabstr)
	*(.note*)
	*(.debug*)
  }
}
