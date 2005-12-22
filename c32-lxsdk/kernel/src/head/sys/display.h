#ifndef __DISPLAY_H
#define __DISPLAY_H

#include <sys/args.h>
#include <x86/console.h>

//=======================================================
/*! informations about a display console. Holds console
   geometrics and informations about the current status
*///=====================================================
typedef struct console{
  char *base;
  char *limit;
  char *currpos;
  byte pitch;
  byte nbrows;
  byte color;
} console;


//===========================================================
// codes de commandes pour SOS_print
//===========================================================

#define CON_ASCII(x)  (0x01+((x)&0xff)<<8)
#define CON_COLOR(fg,bg) (0x02+\
	(((fg)&0xf)<<8)+\
	(((bg)&0xff)<<12))

#define CON_GOTO(x,y) (0x03+\
	(((y)&0xff)<<8)+\
	(((x)&0xff)<<16))

#define CON_CLEAR  0xc
#define CON_SWITCH 0xe

#define CONCODE_ASCII '\x1'
#define CONCODE_COLOR '\x2'
#define CONCODE_GOTO  '\x3'

#define CONCODE_UP '\x18'
#define CONCODE_DN '\x19'
#define CONCODE_RG '\x1a'
#define CONCODE_LF '\x1b'

#define CON_UP "\x18"
#define CON_DN "\x19"
#define CON_RG "\x1a"
#define CON_LF "\x1b"

#define KWARNING "\x2\x4 WARNING:\x2\x07"
#define KERROR "\x2\x4 ERROR:\x2\x07"
#define CON_ESCAPE "\x0e\0\0\0\0\0"

/*! description of the type of a display area.
*/
typedef enum dspAtom{
	DA_NONE=0,	//!< no display
	DA_ASCII,	//!< main item is ASCII code
	DA_BYTE,	//!< main item is xx byte.
	DA_WORD,	//!< main item is xxxx word.
	DA_INT		//!< main item is xxxxxxxx dword.
} dspAtom;

#ifdef __DSP_ENHANCED__
typedef struct dspArea{
  void *data;   	//!< position of the datas to see
  dspAtom basetype;	//!< description of the filter
  byte x,y;		//!< position of the array to draw
  byte color;		//!< description of the target color
  char nbrows;		//!< amount of lines to draw
  char nbcols;		//!< amount of columns to draw (one/atom)
  char datasize;        //!< number of char between 2 items (in data).
  char colpad;
} dspArea;

typedef struct dspBoxPattern {
  char upbar,dnbar,lfbar,rgbar;         //!< borders characters
  char ulc,urc,dlc,drc;   //!< corners characters
} dspBoxPattern;


#ifndef __MODULE__
#ifndef __API_SHOWER_H
void printbox(console *con,char x, char y, char w, char h, dspBoxPattern *ptrn);
void printarea(console *con,dspArea *a);
void printhline(console *con,char x,char y,byte len,
		char stx,char etx,char txt);

void printvline(console *con,char x,char y,byte len,
		char stx,char etx,char txt);
#endif
extern dspBoxPattern bigBox,smallBox;
#endif
#endif

int ktellsize(va_list args, char *msg);
int kformat(va_list args, char* msg, char *target);


#ifndef __MODULE__
int dspTestKey(int k);
void kprint(char *msg, ...);
void kprintc(console *con, char *msg,...);
int kprints(char *buffer,int size,char *msg,...);
extern console banners[];
#endif

#endif
