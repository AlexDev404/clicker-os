/* -- slang -- */
/*****************************************************************************/
/*! \file                                                                    **
 ** \brief Debug System : Traces execution and catches fatal conditions.     **
 ** GOAL: allow display of debug messages under some conditions (for instance**
 **      filtering them by source thread / function, deepness ...)           **
 **      the DEBUG module also tracks function calls (through ENTER & LEAVE) **
 **      and gives more information if system crash.                         **
 **--------------------------------------------------------------------------**
 ** REMARK: we assume that ENTER calls give valid strings as pointers        */
/**--------------------------------------------------------------------------**
 ** Initial Release: PYPE - a long time ago                                  **
 ** Last Change    : PYPE -12-12-99 - indent()/unindent() added              **
 **                  PYPE -04-03-00 - add a "boolean" debug.                 **
 **                  PYPE -09-04-00 - full backtrace if required             **
 **                  PYPE -18-06-00 - "%" allowed in signs                   **
 **                  PYPE -13-09-00 - ported to Clicker                      **
 **                  pype -01-02-01 - anykey() can work in irq handlers      **
 **                  pype -10-11-01 - made it architecture independent       **
 ** Pype - 20-06-01 - DbTop is now glocal.                                   **
 ** Pype - 11-03-03 - Use of "raws" to speed up display, skiplevel exported  **
 ** Last Debug     : PYPE -12-12-99 - fatal corrected (when no trace avl.)   **
 **                  PYPE -21-05-00 - "boolean" corrected                    **
 ** Pype - 09-06-02 - Paranoia mode checks all string & array pointers.      **
 *****************************************************************************/
//#define __NO_DEBUG__
#define __DEBUG_C
#define __DEBUG_STATUS__

#define __PARANOIA__

//#define __DEBUG_INTERRUPTS__
//#define __NO_CRASH_RECOVERY__

#include <sys/global.h>
#include <sys/display.h>
#include <sys/args.h>
#include <sys/sos.h>
#include <sys/interrpt.h>
#include <sys/io.h>
#include <slang.h>
#include <glocals.h>
#include <sys/thread.h>
#include <x86/scancode.h>
#include <sys/kvars.h>

//#define __PARANOIA__
#ifdef __PARANOIA__
#include <mem/paging.h>
#include <einstein.h>
#endif


//====== VARIABLES ===========================================================
symbols group("ksyms.debug")
export ("stack") int   DbStk[DEBUGMAXDEPTH];    //!< stack for debug masks
export ("names") char *DbNam[DEBUGMAXDEPTH]; //!< stack for function names
export("mask") int DbMsk=255; 	       /*!< error display mask */
export ("level") int DbLvl=15;         /*!< maximal debug level required */
export ("pid") int DbPid=0x38;   /*!< thread ID filter */
//! Halt level for fast-forward (SHIFT+SPACE).
/*! at skiplevel -1, fast forward is disabled. Else no "anykey" call will be
 *  taken unless DbLvl doesn't get under the skiplevel. Once this occurs, the
 *  skiplevel is returned to -1
 */

export("skip") int skiplevel=-1;

end
end

int DbNewLine=1;                       /* is a new line required? */
char *NOTRACE="<NO TRACE AVAILABLE>";

#define DbTop getSysGlocals()->_DbTop

//! error messages console
/*! WARNING: we should not use these addresses before they are aligned
 *  with CODE32A.
 */
console debugCon=CONSOLE(1,1,25,LGREY);


int dbDisableThreadRecovery=0;

void indent()
{ 
  int cnt; 
  kprintc(&debugCon,"\n");
  for (cnt=0;cnt<DbTop;cnt++) 
    kprintc(&debugCon,"  ");
  DbNewLine=1;
}
void unindent()                                    
{                               
  int cnt;             
  for (cnt=0;cnt<DbTop;cnt++)
    kprintc(&debugCon,"\b\b");
}



//===========================================================================
//   SIGN sub-function, displays an array of NB items, located from POS 
//   and of type TYPE (characters or integers)
//===========================================================================
void dump_array(int nb,void *pos,char type)
{  int j;
#ifdef __PARANOIA__
   if (pgActivated) {
     int pde=(dword)(l2a((void*)pos))>>22;
     pgSpace *sp=pgCurrSpace();
     if (!(pgIsPresent(sp->directory[pde]))) {
       logBackTrace(NULL);
       kprintc(&debugCon,"<ARY@%x>",pos);
       fatal("invalid argument to kprint(%%a?)");
     }
   }
#endif

   switch(type) {
   case 'i': {
     int *ptr=pos;
     for (j=0;j<nb;j++) {
       kprintc(&debugCon,"%6i ",*ptr);
       ptr++;
     }
   }
   break;
   case 'x': {
     dword *ptr=pos;
     for(j=0;j<nb;j++) {
       kprintc(&debugCon,"%x ",*ptr);
       ptr++;
     }
   }
   break;
   case 'c': {
     unsigned char *ptr=pos;
     for (j=0;j<nb;j++) {
       if (*ptr>32 && *ptr<128) kprintc(&debugCon,"%c  ",*ptr);
       else /*if (*ptr>=128)*/ kprintc(&debugCon,"%2x ",*ptr);
/*       else if (*ptr<16) kprintc(&debugCon,"&%1x ",*ptr);
       else kprintc(&debugCon,"$%1x ",(*ptr)-16);*/
       ptr++;
     }
   }
   break;   
   default:
     for (j=0;j<nb;j++)
       kprintc(&debugCon,"# ");
   }
}

symbols
group("ksyms")     

     export("enter")
     //====================================================================
     //! Tell we come into a new function: 
     /*! display the current level and the function name.
      *///=================================================================
void enter(int mask, char *name)
{
  DbTop++;
  if (!DbPid || DbPid==kCurrentTask()) {

  if (DbTop<DbLvl) {
    if((mask & DbMsk)==mask) {
      if (!DbNewLine) { DbTop--; indent(); DbTop++; }
      kprintc(&debugCon,"%i: Entering [%C%s%C]",
	      DbTop,CON_COLOR(WHITE,BLACK),name,CON_COLOR(LGREY,BLACK));
      indent();
    }
    DbNam[DbTop]=name;   // store the function name
    DbStk[DbTop]=mask;   // store the current mask
  }
  }
}


export("leave")
//===========================================================================
//! Tells DEBUG we got out of a procedure.
//===========================================================================
void leave()
{ 
  int i;
  if (!DbPid || DbPid==kCurrentTask()) {
  if (DbLvl>0 && DbTop<DbLvl && ((DbStk[DbTop] & DbMsk)==DbStk[DbTop])) {
    DbTop--;
    if (!DbNewLine) indent();
    else kprintc(&debugCon,"\b\b");
    kprintc(&debugCon,"%i: [%C%s%C] done.",
	    DbTop+1,CON_COLOR(WHITE,BLACK),DbNam[DbTop+1],CON_COLOR(LGREY,BLACK));
    indent();
  }
  else DbTop--;
  if (DbTop<skiplevel) skiplevel=-1;
  } else DbTop--;
  if (DbTop<0) {
    DbTop=10; 
    logBackTrace(NULL);
    fatal("DbTop<0: unbalanced enter/leave");
  }
}

export("intleave")
//===========================================================================
//!  Tells we got out of a function (with appropriate return code)
//===========================================================================
int intleave(int r)
{
  int i;
  if (!DbPid || DbPid==kCurrentTask()) {
  if (DbLvl>0 && DbTop<DbLvl && ((DbStk[DbTop] & DbMsk)==DbStk[DbTop])) {
    DbTop--;
    if (!DbNewLine) indent();
    else kprintc(&debugCon,"\b\b");
    kprintc(&debugCon,"%i: [%C%s%C] done, return code %x.",
	    DbTop+1,CON_COLOR(WHITE,BLACK),DbNam[DbTop+1],CON_COLOR(LGREY,BLACK),r);
    indent();
  }
  else DbTop--;
  } else DbTop--;
  if (DbTop<0) {DbTop=10; fatal("unbalanced enter/leave");}
  return r;
}




export("sign")
     //====================================================================
     //!  Display a debug message. 
     /*!  message format is PRINTF-like
      *///=================================================================
void sign(char *s,...)
{ 
  va_list para;              /* access pointer to call parameters */
  char t;                   /* buffer char */
  char *raws=NULL; // where does the the rawstring starts ?

  va_start (para,s);
  if (!DbPid || DbPid==kCurrentTask()) {

  if (DbTop<DbLvl && ((DbStk[DbTop] & DbMsk)==DbStk[DbTop])){
    while (t=*s){
      if (t=='%'){
	int digits=0;

	if (raws) {
	  // displays every non-command character up to now.
	  *s=0;
	  kprintc(&debugCon,"%s",raws);
	  *s='%';
	  raws=NULL;
	}

	if (*(s+1)>='0' && *(s+1)<='9')
	  digits=*(s++)-'0';
	switch(*(s+1)){
	case '%':
	  kprintc(&debugCon,"%%");
	  s+=2;
	  break;
	case 'c':
	  kprintc(&debugCon,"%c",va_arg(para,char));
	  s+=2;
	  break;
	case 'i':                      /* integer */
	  kprintc(&debugCon,"%i",va_arg(para,int));
	  s+=2;
	  break;
	case 'x':                      /* integer */
	  kprintc(&debugCon,"%x",va_arg(para,int));
	  s+=2;
	  break;
	case 's': {
	  char *str=(char *)va_arg(para,char*);
	  kprintc(&debugCon,"%s",str?str:"<nil>");
	  s+=2;
	  break;
	}
	case 'a':   /* show an array : taille - position */
	  { int nb=va_arg(para,int);	
	    void *ptr=(void *)va_arg(para,void *);
	    dump_array(nb,ptr,*(s+2));
	    s+=3;
	    break;
	  }
	case 'b': /* "%b",val,s1,s2 : if val show(s1) else show(s2) */
	  {
	    int v=va_arg(para,int);
	    char *s1=(char *)va_arg(para,char *);
	    char *s2=(char *)va_arg(para,char *);
	    if (v) kprintc(&debugCon,"%s",s1);
	    else kprintc(&debugCon,"%s",s2);
	    s+=2;
	    break;
	  }
#ifdef __ENHANCED_DEBUG__
	  /*** WARNING ***
	   * these enhanced debugs are less safe and not yet tested
	   * in Clicker kernel
	   */
	  /* BitFields "%B",valeur,structure d'infos */
	case 'B':
	  {
	    int v=va_arg(para,int);
	    debugEnum *e=(debugEnum *)va_arg(para,void*);
	    
	    if (e) {
	      kprintc("%C",CON_COLOR(LCEYLAN,BLACK));
	      for(;e && v && e->value;e++)
		if (v&e->value) {
		  v=v&(~e->value);		  
		  kprintc(&debugCon,v?"%s|":"%s",e->name);
		  
		}
	      if (v) kprintc(&debugCon,"%x",v);
	      kprintc("%C",CON_COLOR(LGREY,BLACK));
	    }
	    else kprintc(&debugCon,"%x",v);
	    s+=2;
	    break;
	  }
	  /* Enumération: "%e",valeur,structure d'infos 
	     La structure d'infos est terminée par (x,NULL) */
	case 'e':
	  {
	    int value=va_arg(para,int);
	    debugEnum *e=(debugEnum*) va_arg(para,void*);
	    
	    if (e) {
	      for(;e->name && e->value!=value;e++);
	      if (e->name) 
		kprintc(&debugCon,"%C%s%C",
			CON_COLOR(LCEYLAN,BLACK),e->name,CON_COLOR(LGREY,BLACK));
	      else kprintc(&debugCon,"%d",value);
	    }
	    else kprintc(&debugCon,"%d",value);
	    s+=2;
	    break;
	  }
	case 'r': 
	  {
	    /* Affiche un RECORD de manière récursive. */
	    void *record=(void*)va_arg(para,void*);
	    debugRecord *template=(debugRecord*)va_arg(para,void*);
	    int i;
	    char call[3]={'%','i',0};
	    
	    if (record && template)   {
	      if (template->name)
		kprintc(&debugCon,"structure %s @ %x:",template->name,record);
	      else
		kprintc(&debugCon,"structure <noname> @ %x:",record);
	    }
	    else {
	      if (!record)
		kprintc(&debugCon,"<nil>");
	      else 
		kprintc(&debugCon,"<invalid template>");
	      s+=2;
	      break;
	    }
	    for (i=0;i<template->nb;i++) {
	      void *field=template->fields[i].offset+record;
	      sign("\n");
	      kprintc(&debugCon,"  %s= ",template->fields[i].name);
	      /* Composantes d'un record: */
	      switch(template->fields[i].code) {
	      case 'e':
		sign("%e",*(int*)field,template->fields[i].extra[0]);
		break;
		/* caractère. */
	      case 'c': 
		sign("%c",*(char*)field);
		break;
		/* chaîne dans le record (extra=longueur+caractère terminal)*/
	      case 'C':{
		int j;
		char *c;
		c=(char*)field;
		sign("[");
		for (j=0;j<(int)template->fields[i].extra[0]
		       && *c!=(int)template->fields[i].extra[1]
		       ;j++){
		  sign("%c",*c);
		  c++;
		}
		sign("]");
		break;
	      }
	      case 'i':
	      case 'x':
	      case 's':
		call[1]=template->fields[i].code;
		sign(call,*(int*)field);
		break;
	      case 'b':
		sign("%b",
		     *(int*)field,
		     template->fields[i].extra[0],		   
		     template->fields[i].extra[1]);
		break;
	      default:
		kprintc(&debugCon,"#UNKNOWN#FIELD#");
	      }
	    }
	    s+=2;
	    break;
	  }
#endif	  

	default:      
	  kprintc(&debugCon,"%C#%C",CON_COLOR(LRED,BLACK),CON_COLOR(LGREY,BLACK));
	  s++;
	  break;
	}
	DbNewLine=0;     // on a écrit sur cette ligne !
      }
      else {
	if (t=='\n') {
	if (raws) {
	  // displays every non-command character up to now.
	  *s=0;
	  kprintc(&debugCon,"%s",raws);
	  *s='\n';
	  raws=NULL;
	}
	indent();
	s++;
	
	} else
	if (t=='\x17') {
	  if (raws) {
	    // displays every non-command character up to now.
	    *s=0;
	    kprintc(&debugCon,"%s",raws);
	    *s='\x17';
	    raws=NULL;
	  }
	  anykey();
	  s++;
	}
	else {
	  //	  kprintc(&debugCon,"%c",t);
	  if (!raws) raws=s;
	  s++;
	  DbNewLine=0;
	}
      }
    }
  
    if (raws) {
      // displays every non-command character up to now.
      kprintc(&debugCon,"%s",raws);
    }
  } //dbtop vs dblvl
  } //dbpid
}


export("anykey")
     //======================================================================
     //!  Wait a [SPACE] press
     /*! If the system detects a hardware interrupt (I bit cleared), we just
      *  shortcut this call, unless __DEBUG_INTERRUPTS is defined.
      *  Note that, on some systems (IBM thinkPad), debugging interrupts
      *  might lock keyboard interrupts
      *///====================================================================
void anykey(void)
{
  if (!DbPid || DbPid==kCurrentTask()) {

  if (DbTop<DbLvl && ((DbStk[DbTop] & DbMsk)==DbStk[DbTop])) {
#ifdef __DEBUG_STATUS__
    kprintc(&(banners[1]),"%C<key>",CON_GOTO(0,0));
#endif
    if (skiplevel==-1) {
      if (irqEnabled()) {
	while (dspTestKey(sc(SPACE)));
	while (! dspTestKey(sc(SPACE)));
	if (dspTestKey(sc(SHIFT))) skiplevel=DbTop;
      } else {
#ifdef __DEBUG_INTERRUPTS__
	CORE_WAITKEY()
#endif
      }

    }
#ifdef __DEBUG_STATUS__
    kprintc(&(banners[1]),"%C<run>%C[%x]",
	CON_GOTO(0,0),CON_GOTO(70,0),DbPid);
#endif
  }
  }
}

export("error")
//===========================================================================
//!  Abnormal program termination (system failure)
//===========================================================================
void error(char *cause)
{
  char *location;
  int l=(DbTop<DbLvl)?DbTop:DbLvl;
  location=(DbNam[l])?DbNam[l]:NOTRACE;
  SOS_show(1);
  kprintc(&debugCon,"\nError in %s : %s\x17\n",
	  location,
	  cause);
  SOS_exit();
}

export("fatal")
void fatal(char *cause)
{
  char *location;
  int l=(DbTop<DbLvl)?DbTop:DbLvl;

  if (cause) {
    if (DbNam[l]) location=DbNam[l];
    else location=NOTRACE;
    SOS_show(1);
    kprintc(&debugCon,"\nFatal Error in %s : %s\n",
	    location,cause);

  }
#ifdef __DEBUG_STATUS__
    kprintc(&(banners[1]),"%C<ERR>",CON_GOTO(0,0));
#endif
	if (irqEnabled()) {
		while (dspTestKey(sc(SPACE)));
		while (! dspTestKey(sc(SPACE)));
		if (dspTestKey(sc(SHIFT))) skiplevel=DbTop;
	} else {
	}
  {
    int i;

    kprintc(&debugCon,"BackTrace:\n");
    for(i=0;i<=l;i++)
      kprintc (&debugCon,"%2i:%s\n",i,DbNam[i]?DbNam[i]:NOTRACE);
  }
#ifndef __NO_CRASH_RECOVERY__
  if (initLevel >= INIT_STAGE4 && dbDisableThreadRecovery)
	threadCrashRecovery();
#endif
#ifdef __DEBUG_STATUS__
    kprintc(&(banners[1]),"%C<OUT>",CON_GOTO(0,0));
#endif
	if (irqEnabled()) {
		while (dspTestKey(sc(SPACE)));
		while (! dspTestKey(sc(SPACE)));
		if (dspTestKey(sc(SHIFT))) skiplevel=DbTop;
	}
  DbPid=8; // 0x08 is the segment code and will never match any TSS.
  SystemCrash=1;
  SOS_crash();
}


end // group ksyms
end //symbols
