/* -- slang -- */
/*******************************************************************
 ** Name:       Display	(dsp)					  **
 ** Class:	Embedded module 				  **
 ** User:	the whole kernel				  **
 **===============================================================**
 ** Goal:	Manage the system console (display and keyboard)  **
 **---------------------------------------------------------------**
 ** Interface:  displayInit() : fires up the service              **
 **             dspTestKey(k) : checks if key K is currently press**
 **             kprint(msg...): displays a message                **
 **           kprintc(c,msg..): displays a message on a console   **
 **        kprints(buf,msg...): formats a message to a buffer     **
 **---------------------------------------------------------------**
 ** TODO: we should have some technique to tell the size of the   **
 **       buffer receiving a formatted string to __kprint_internal**
 **---------------------------------------------------------------**
 ** Initial Release: Pype -- 31/08/00 (need no in exceptions!)    **
 ** Last Debug     : Pype -- 03.02.01 NULL string supported       **
 ** Last Change    : Pype -- 30.09.00 vline/hline/box extensions  **
 **                  pype -- 01.02.01 make/break codes in eventType*
 **                  Pype -- 18.03.01 init logConsole too.        **
 **    Pype -- 11.04.01 making buffer a "glocal" variable         **
 **    Pype -- 12.04.01 interrupt-safe printing. 		  **
 **    Pype -- 24.11.01 introducing kprints                       **
 ******************************************************************/


#include <sys/global.h>
#include <sys/args.h>
#include <sys/display.h>
#include <sys/interrpt.h>
#include <sys/io.h>
#include <sys/sos.h>
#include <koLib/bitfield.h>
#include <x86/scancode.h>
#include <glocals.h>
#include <slang.h>

//#define __PARANOIA__
#ifdef __PARANOIA__
#include <mem/paging.h> //for paranoia mode only :)
#include <einstein.h>
extern int pgActivated;
#endif
static int _consoleSwap(int no,void *data);
static int _readKey(int no, void *data);
static int _clearDebug(int no, void *data);

//==================================================================
// Data structures for DISPLAY component
//==================================================================

//! hexadecimal digits, used in __kprint_internal
extern char HexTable[16];// asm("HexTable");
extern console logCon;

symbols
export("services-var.display.banners")
//! Banners consoles (oneliners, just for console titles)
/*! MUST be aligned before used.
*/
console banners[4]={
  CONSOLE(0,0,0,BLUE*16+WHITE),
  CONSOLE(1,0,0,GREEN*16+WHITE),
  CONSOLE(2,0,0,CEYLAN*16+WHITE),
  CONSOLE(3,0,0,MAGENTA*16+WHITE)
};
end

char dsp_buffer[257];

#ifdef __DSP_ENHANCED__
#include "enhanced/display.c"
#endif

//! has 1 bit per keyboard key (1=pressed, 0=released)
dword dspKeyStatus[bitarray(128,1)];
byte eventType=0;// (0: makecode, 1: breakcode)

//! main keyboard handler
/*! reads keyboard port and write found infos in dspKeyStatus
*/

irqHandler dspReadKeyHnd={pname:"read key(display.c)"};
irqHandler dspConsoleSwapHnd={pname:"swapconsole(display.c)"};
irqHandler dspClearDebugHnd={pname:"clearDebug(display.c)"};

extern console debugCon;
extern int DbMsk;

//================================================================
//! Display initialisation
/*! Registers keyboard handlers and set up consoles
 */
//================================================================
/**** modinit_h ****/
kStatus displayInit()
{
  int i,oldmask,j;

  debugCon.base-=(int)code32a;
  debugCon.limit-=(int)code32a;
  logCon.base-=(int)code32a;
  logCon.limit-=(int)code32a;

  enter(DBMISC,"display::init");
  sign("registering interrupt handlers\n");
  irqSetHandler(irq(KEYBOARD_IRQ),&dspConsoleSwapHnd,
		_consoleSwap,(void*)dspKeyStatus,
		IRQ_ACTIVE|IRQ_LEVELBLOCK,14);

  irqSetHandler(irq(KEYBOARD_IRQ),&dspReadKeyHnd,
		_readKey,(void*)dspKeyStatus,
		IRQ_ACTIVE|IRQ_LEVELBLOCK,15);

  irqSetHandler(irq(KEYBOARD_IRQ),&dspClearDebugHnd,
		_clearDebug,(void*)dspKeyStatus,
		IRQ_ACTIVE|IRQ_LEVELBLOCK,13);

  sign("showing banners\n");

  for (i=0;i<4;i++) {
	banners[i].base-=(int)code32a;
	banners[i].limit-=(int)code32a;
	kprintc(&(banners[i]),
		" -\xc4\xc4\xc4 Welcome to Clicker32 system \xc4\xc4"
		" this is console %2x -\xc4- HAve a l0t of Fun --",
		i+1);
  }
  kprint("buffer = %x, glocal buffer = %x, \n glocal address =%x\n",
	 dsp_buffer,(getSysGlocals()->dsp_buffer),
	 &(getSysGlocals()->dsp_buffer));

  leave();
}


//==================================================================
//! Check wether _k_ key is pressed
//==================================================================
int dspTestKey(int k)
{
  return setGetBits(dspKeyStatus,k,1);
}

//===================================================================
//! main display part
/*! formats a message_msg_ to _buffer_ from s _buffer_ from position
 *  _p_. Arguments list has been caught from the caller and is _args_
 *  -----------------------------------------------------------------
 *  returns the end-of-message position within the buffer.
 *  note: _p_ and _buffer_ now come from GLOCALS -> one per thread:-)
 *  BUT if you give an argument to "target", then you can override
 *  those choices (for instance, to implement a kprints function)
 *///================================================================
int __kprint_internal(va_list args, char *msg, char *target)
{
  register char *buffer;
  register int *offset;
  int local_offset;

  if (!target) {
    buffer=getSysGlocals()->dsp_buffer;
    offset=&(getSysGlocals()->dsp_ptr);
  } else {
    buffer=target;
    offset=&local_offset;
    local_offset=0;
  }

#define p (*offset)

  while(*msg) {
    if (*msg!='%') {
	buffer[p++]=*(msg++);
    }
    else
      if (*(msg+1)=='%') {buffer[p++]='%'; msg+=2;}
      else {
	void *arg=va_arg(args,void*);
	int digits=0;
	msg++;

	if (*msg >= '0' && *msg <= '9')
	  digits=*(msg++)-'0';

	switch(*msg) {
	case 's':
#ifdef __PARANOIA__
	if (pgActivated) {
	  int pde=(dword)(l2a((void*)arg))>>22;
	  pgSpace *sp=pgCurrSpace();
	  if (!(pgIsPresent(sp->directory[pde]))) {
	    logBackTrace(NULL);
	    kprints(buffer+p,14,"<STR@%x>",arg);
	    p+=14;
	    fatal("invalid argument to kprint(%%s)");
	    break;
	  }
	}
#endif

	if (arg)
	{
	  /* a string (no command) */
	  int l=strlen((char*)arg);
	  int q=p;
	  p+=l;
	  memcpy(buffer+q,(char *)arg,l);
	  break;
	} else {
	  int q=p;
	  p+=7;
	  memcpy(buffer+q,"<null>",7);
	  break;
	}
	case 'c':
	  /* a single character */
	  buffer[p++]=CONCODE_ASCII;
	  buffer[p++]=(int)arg;
	  break;
	case 'C': {
	  /* a SOS_print command... */
	  int all=(int)arg;
	  char code=all&0xff;
	  
	  buffer[p++]=code;
	  switch(code){
	  case CONCODE_ASCII:
	  case CONCODE_COLOR:
	    buffer[p++]=(all>>8)&0xff;
	    break;
	  case CONCODE_GOTO:
	    buffer[p++]=(all>>8)&0xff;
	    buffer[p++]=(all>>16)&0xff;
	    break;
	  }
	  break;
	}
	case 'i': {
	  /* an int */
	  int v,i,q;
	  if ((int)arg < 0)
	    buffer[p++]='-';
	  if (!digits)
	    for (digits=0,v=(int)arg;v;digits++,v=v/10);
	  if (!digits) digits=1;
	  v=(int)arg;
	  if (v<0) v=-v;
	  q=p;
	  p+=digits;
	  for (i=digits;i;i--) {
	    buffer[q+i-1]='0'+(v%10);
	    v=v/10;
	  }
	  break;
	}
      case 'x': {
	/* an hexadecimal int */
	dword i,a=(int)arg;
//	int q=p;
	if (!digits) digits=8;
	p+=digits;
	for (i=0;i<digits;i++) {
	  buffer[p-1-i]=HexTable[a&0xf];
	  a=a>>4;
	}
	break;
      }
      default:
	/* an unknown command. */
	buffer[p++]=168;
      }
	msg++;
    }
  }
  return p;
#undef p
}

/*! \addtogroup KPI microkernel.KPI
 * Kernel Programming Interface -- the kernel "runtime"
 * @{
 */


symbols
//==================================================================
//! Display a message on the "default console"
//==================================================================
group("ksyms")
     export("kprint")
void kprint(char *msg, ...)
{
  va_list args;
  register sysGlocals *sg=getSysGlocals();
  int start=sg->dsp_ptr++;

#ifdef __PARANOIA__
  {
    char *d=sg->dsp_buffer;
    int i=sg->dsp_ptr;

    // let's check the buffer has been allocated properly ..
    if (sg->dsp_buffer!=dsp_buffer) {
      sg->dsp_buffer=dsp_buffer;
      sg->dsp_ptr=1;
      kprint("DSP: !%x + %x (%s)",d,i,msg);
      SOS_exit();
      fatal("invalid display buffer");
    }

    if (sg->dsp_ptr<0 || sg->dsp_ptr>256) {
      sg->dsp_ptr=1;
      kprint("kprint DSP: %x + !%x (%s)",d,i,msg);
      SOS_exit();
      fatal("display buffer overflow");
    }
  }
#endif

  va_start(args,msg);
  if (!sg->dsp_buffer){
    sg->dsp_buffer=(char *)kalloc(KMEM_USER,257);
    start=0;      //sg->dsp_buffer;
    sg->dsp_ptr=1;
  }
  __kprint_internal(args,msg,NULL);
  sg->dsp_buffer[(sg->dsp_ptr)++]=0;
  SOS_print(sg->dsp_buffer+start+1);
#ifdef __PARANOIA__
  {
    char *d=sg->dsp_buffer;
    int i=sg->dsp_ptr;

    if (i<start) {
      sg->dsp_buffer=dsp_buffer;
      sg->dsp_ptr=1;
      kprint("kprint damaged start %x: !%x + %x (%s)",start,d,i,msg);
      SOS_exit();
    }
  }
#endif
  sg->dsp_ptr=start;

}

//==================================================================
//! Displays a message on the given console
//==================================================================
export("kprintc")
void kprintc(console *con,char *msg,...)
{
  va_list args;
  int i,j=(int)con;
  register sysGlocals *sg=getSysGlocals();
  register int* p=&(sg->dsp_ptr);
  int start=sg->dsp_ptr++;
#ifdef __PARANOIA__
  {
    char *d=sg->dsp_buffer;
    int i=sg->dsp_ptr;

  // let's check the buffer has been allocated properly ..
  if (sg->dsp_buffer!=dsp_buffer) {
    sg->dsp_buffer=dsp_buffer;
    sg->dsp_ptr=1;
    kprint("kprintc DSP: !%x + %x (%s)",d,i,msg);
    SOS_exit();
    fatal("invalid display buffer");
  }

  if ((sg->dsp_ptr<0) || (sg->dsp_ptr>256)) {
    sg->dsp_ptr=1;
    kprint("kprintc DSP: %x + !%x (%s)",d,i,msg);
    SOS_exit();
    fatal("display buffer overflow");
  }


  // let's check the console is some valid one ...
  if (con->base<a2l((void*)0xb0000) || con->base>a2l((void*)0xc0000)) {
    kprint("kprintc console @ %x [%x..%x] (%s)\n",
	   con,con->base,con->limit,msg);
    SOS_exit();
     fatal("invalid target console");
   }
  }
#endif
  va_start(args,msg);

  if (!sg->dsp_buffer) {
    sg->dsp_buffer=(char*)kalloc(KMEM_USER,257);
    start=0;   //sg->dsp_buffer;
    *p=1;
  }

  sg->dsp_buffer[(*p)++]=CON_SWITCH;
  (*p)+=sizeof(int);
  memcpy(sg->dsp_buffer+(*p)-sizeof(int),&j,sizeof(int));
  __kprint_internal(args,msg,NULL);
  sg->dsp_buffer[(*p)++]=0;
  SOS_print(sg->dsp_buffer+start+1);
#ifdef __PARANOIA__
  {
    char *d=sg->dsp_buffer;
    int i=sg->dsp_ptr;

    if (*p<start) {
      sg->dsp_buffer=dsp_buffer;
      sg->dsp_ptr=1;
      kprint("kprint damaged start %x: !%x + %x (%s)",start,d,i,msg);
      SOS_exit();
    }
  }
#endif
  *p=start;
}


export("kprints")
int kprints(char *buffer,int size,char *msg,...)
{
  int n;
  va_list args;
  va_start(args,msg);

  n=__kprint_internal(args,msg,buffer);
  buffer[n]=0;
  if (n>size) fatal("kprints buffer overflow!");
  return n;
}

end // group ksyms
end // symbols

/*! \@} */

extern int skiplevel;


//===========================================================
//! key reads handler
/*! reads _KEYBOARD_PORT_ and changes _dspKeyStatus_ 
*///=========================================================
int _readKey(int no, void *data)
{
  byte t;
//  enter(DBINT|DBMISC|DBSUB|DBSYNC,"readKey");
  t=READ_KEYBOARD();/*inb(0x60);*/
  //sign("read keyboard : %2x\n",t);
  if (t==SYSREQ_SCANCODE) {
    kreset();
    SOS_exit();
  }
 // sign("%b code\n",t&128,"break","make");
  setSetBits((dword *)data,t&127,1,(t&128)?0:1);
  eventType=t&128;
  // check "pause" to force back anykey.
  if (t==0xc5) {
    if (skiplevel!=-1) log(KLOG_LOG,0,"BREAK");
    skiplevel=-1;
  }
//  sign("current key state [%ac]\n",16,data);
  return /*intleave(*/SUCCESS/*)*/;
}

//===========================================================
//! wipes Debug console
//===========================================================
int _clearDebug(int no, void *data)
{
  int ctrl=setGetBits((dword*) data, CTRL_SCANCODE,1);
  int ret=FAIL;

  sign("-- CLEAR --");
  enter(DBINT|DBMISC|DBSUB,"clearDebug");
  if (ctrl && setGetBits((dword*) data, Q_SCANCODE+8,1)) {
    kprintc(&debugCon,"%C",CON_CLEAR);
    ret=SUCCESS;
  }
  return intleave(ret);
}


//===========================================================
//! multi-console management handler
/*! tests SHIFT and F1-F4 keys and switch console with SOS
 *///========================================================
int _consoleSwap(int no, void *data)
{
  int shft=setGetBits((dword*)data,SHIFT_SCANCODE,1);
  int ctrl=setGetBits((dword*) data, CTRL_SCANCODE,1);
  int ret=FAIL;
  int fkeys;
 
  if (shft) {
    for (fkeys=0;fkeys<4;fkeys++)
      if (setGetBits((dword*)data,F1_SCANCODE+fkeys,1)) break;
    if (fkeys!=4) {
      enter(DBINT|DBMISC|DBSUB,"swapConsole");
      sign("swapping to console %i",fkeys);
      SOS_show(fkeys);
      return intleave(SUCCESS);
    }
  }
  if (ctrl && setGetBits((dword*) data, Q_SCANCODE+8,1)) {
    kprintc(&debugCon,"%C",CON_CLEAR);
    ret=SUCCESS;
  }
}

#include "tests/display.c"

/**** modinit ****
 {"display",2,displayInit,testEnhanced},
*****************/
