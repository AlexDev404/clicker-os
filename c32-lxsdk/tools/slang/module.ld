/* invoke : ld -T kernel.ld -o kernel.kof -n -s */
OUTPUT_FORMAT("coff-go32")
ENTRY("_moduleLinkInfos")
SECTIONS {
  . = SIZEOF_HEADERS;
  .text 0: {
	test.o(.text)
	print.o(.text)
	. = ALIGN(0x10);
  }
  .data (ADDR(.text) + SIZEOF(.text)) : {
	test.o(.data)
	print.o(data)
	. = ALIGN(0x10);
  }
  .bss (ADDR(.data) + SIZEOF(.data)) : {
	*(.bss)
	*(COMMON)
  }
  .link(ADDR(.data) + SIZEOF(.data)) : {
	C32_MODULE_TRAILER = .;
	exports.o(.data)
	exports.o(.text)
  }

}
