/********************************************************************
 ** Name:       Display	(dsp)					   **
 ** Class:	Embedded module 				   **
 ** User:	the whole kernel				   **
 **================================================================**
 ** Goal:	Manage the system console (display and keyboard)   **
 **----------------------------------------------------------------**
 ** Interface:  displayInit() : mise en place du service           **
 **             dspTestKey(k) : teste si la touche k est enfoncée  **
 **             kprint(msg...): affiche un message                 **
 **             kprintc(msg..): affiche un message sur une console **
 **----------------------------------------------------------------**
 ** Initial Release: Pype -- 31/08/00 (need no in exceptions!)     **
 ** Last Debug     : none                                          **
 ** Last Change    : Pype -- 30.09.00 vline/hline/box extensions   **
 *******************************************************************/

//#define __test_me__
//#define __DSP_ENHANCED__

#include <sys/global.h>
#include <stdarg.h>
#include <sys/display.h>
#undef __DSP_ENHANCED__
//#include <sys/interrpt.h>
//#include <sys/io.h>
//#include <sys/sos.h>
//#include <koLib/bitfield.h>
//#include <sys/scancode.h>


//==================================================================
// Structures de données exploitées par le module DISPLAY.
//==================================================================

dspBoxPattern smallBox;
dspBoxPattern bigBox;

//! Table des digits hexa, utilisé dans __kprint_internal
char hexdigits[16]="0123456789abcdef";
char buffer[257];

#ifdef __DSP_ENHANCED__
#include "enhanced/display.c"
#endif

char offScreen[80][25];

console banners[4];

kStatus displayInit()
{
}


  

//==================================================================
//! Teste si la touche _k_ est enfoncée
//==================================================================
int dspTestKey(int k)
{/*
   return setGetBits(dspKeyStatus,k,1);
 */
}

//===================================================================
//! partie principale de l'affichage
/*! prend un message _msg_ et le formate vers _buffer_ à partir de
    la position _p_. La liste des arguments a été capturée par l'appe
    -lant et est repérée par _args_                                
    -----------------------------------------------------------------
    retourne la position de fin du message dans buffer.
*///=================================================================
int __kprint_internal(va_list args, char *msg, int p)
{
  while(*msg) {
    if (*msg!='%') buffer[p++]=*(msg++);
    else 
      if (*(msg+1)=='%') {buffer[p++]='%'; msg+=2;}
      else {
	void *arg=va_arg(args,void*);
	int digits=0;
	msg++;
      
	if (*msg >= '0' && *msg <= '9')
	  digits=*(msg++)-'0';
      
	switch(*msg) {
	case 's': {
	  /* a string (no command) */
	  int l=strlen((char*)arg);
	  memcpy(buffer+p,(char *)arg,l);
	  p+=l;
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
	  int v,i;
	  if ((int)arg < 0)
	    buffer[p++]='-';
	  if (!digits)
	    for (digits=0,v=(int)arg;v;digits++,v=v/10);
	  if (!digits) digits=1;
	  v=(int)arg;
	  if (v<0) v=-v;
	  for (i=digits;i;i--) {
	    buffer[p+i-1]='0'+(v%10);
	    v=v/10;
	  }
	  p+=digits;
	  break;
	}
      case 'x': {
	/* an hexadecimal int */
	dword i,a=(int)arg;
	if (!digits) digits=8;

	for (i=0;i<digits;i++) {
	  buffer[p+digits-1-i]=hexdigits[a&0xf];
	  a=a>>4;
	}
	p+=digits;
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
}

//==================================================================
//! affiche un message sur la "console actuelle"
//==================================================================
/*
  void kprint(char *msg, ...)
  {
  va_list args;
  
  va_start(args,msg);
  buffer[__kprint_internal(args,msg,0)]=0;
  UNIX_print(buffer);
  }
*/

//==================================================================
//! affiche un message sur une console déterminée
//==================================================================
void kprintc(console *con,char *msg,...)
{
  va_list args;
  int i,j=(int)con;

  va_start(args,msg);
  /*
    buffer[0]=CON_SWITCH;
    memcpy(buffer+1,&j,sizeof(int));
  */
  buffer[__kprint_internal(args,msg,0)]=0;
  printf("KPRINTC:\"%s\"\n",buffer);
}

//===========================================================
//! handler de lecture des touches
/*! inspecte le contenu de _KEYBOARD_PORT_ et modifie 
  _dspKeyStatus_ en conséquence.
*///=========================================================
int _readKey(int no, void *data){}


//===========================================================
//! Efface la console de Debug.
//===========================================================
int _clearDebug(int no, void *data){}


//===========================================================
//! handler de gestion multi-console
/*! teste les touches SHIFT et F1 à F4 et change la console
 *  visible (en appelant SOS_show)
 *///========================================================
int _consoleSwap(int no, void *data){}

void printbox(console *con, char x,char y, char w, char h, dspBoxPattern *p)
{
  printf("PRINTBOX: (%i,%i) - (%i,%i)\n",x,y,x+w,y+h);
}

void printarea(console *con, dspArea *a)
{
  printf("PRINTAREA\n");
}

void printhline(console *con,char x,char y,char len,
		char stx,char etx,char txt)
{
  printf("LINE (%i,%i) - (%i,%i)\n",x,y,x+len,y);
}

void printvline(console *con,char x,char y,char len,
		char stx,char etx,char txt)
{
  printf("LINE (%i,%i) - (%i,%i)\n",x,y,x,y+len);
}

dspBoxPattern bigBox;

kStatus nfoRegister(char *name, void (*print)(console *))
{
  printf("Registers info panel %s\n",name);
  return SUCCESS;
}

nfoSetAction(char k,void (*action)(console *con,char k))
{
  printf("Registering key association\n");
}  

/**** modinit ****
 {"display",2,displayInit,testEnhanced},
*****************/
