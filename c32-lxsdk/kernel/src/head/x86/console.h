#ifndef __X86_CONSOLE_H
#define __X86_CONSOLE_H

#ifndef __IA32__
#error "wrong architecture: IA32 expected"
#endif

//! this is the scanning-port for keyboard control
#define KEYBOARD_PORT 0x60

//! how many physical console does the system offer ??
#define CONSOLE_NUMBER 4

//! declares a console for physical screen #num, covering rows #s to #e
#define CONSOLE(cnum,s,e,colorz) {\
  base:(char*)0xb8000 + 0x1000 * cnum + 0xa0 * s,\
  limit:(char*)0xb8000 + 0x1000 * cnum + 0xa0 * (e+1),\
  currpos:NULL,\
  pitch: 160, \
  nbrows: e-s,\
  color: colorz\
}
 
//! the code for colors. This is implementation-specific as SOS don't translate them ...
typedef enum kcolors{
  BLACK,BLUE,GREEN,CEYLAN,RED,MAGENTA,BROWN,LGREY,
  GREY,LBLUE,LGREEN,LCEYLAN,LRED,LMAGENTA,YELLOW,WHITE
} kcolors;

#define READ_KEYBOARD() inb(KEYBOARD_PORT)
#define CORE_WAITKEY() \
	while (inb(0x60)<128);\
	while (inb(0x60)>=128);
#define KEYBOARD_IRQ 1

#endif
