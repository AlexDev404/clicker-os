/* invoke : ld -T kernel.ld -o kernel.kof -n -s */
OUTPUT_FORMAT("coff-go32")
ENTRY("_start")
SECTIONS {
  . = SIZEOF_HEADERS;
  .text 0: {
	*(.text)
	. = ALIGN(0x10);
  }
  .data (ADDR(.text) + SIZEOF(.text)) : {
	*(.data)
	. = ALIGN(0x10);
  }
  .bss (ADDR(.data) + SIZEOF(.data)) : {
	*(.bss)
	*(COMMON)
	. = ALIGN(0x10);
  }
  _kerneltop = .;
}
