/* invoke : ld -T kernel.ld -o kernel.kof -n -s */
OUTPUT_FORMAT("coff-go32")
ENTRY("_moduleLinkInfos")
SECTIONS {
  . = SIZEOF_HEADERS;
  .text 0: {
  .absolut= .;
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
	. = ALIGN(0x04);
  }
  .link(ADDR(.bss) + SIZEOF(.bss)) : {
	C32_MODULE_TRAILER = .;
	exports.o(.link)
	exports.o(.strs)
	. = ALIGN(0x04);
  }

}
