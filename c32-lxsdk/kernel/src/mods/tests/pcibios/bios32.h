#define WORD(a,b,c,d) a+b*256+c*65536+d*256*65536

#define BIOS32_CURRVERSION 0
#define BIOS32_MAGIC ( WORD('_','3','2','_') )

#define BIOSPCI_MAGIC (WORD('$','P','C','I'))
#define BIOSPNP_MAGIC (WORD('$','A','C','F'))


struct Bios32Header {
  dword magic;          // signature _32_
  dword entry;          // physical address of the BSD entry point
  byte version;         // header structure version, currently 00
  byte length;          // header structure length, currently 01
  byte checksum;        // checksum (8-bit sum of all bytes in structure,
         //                including this one, should equal zero
};
