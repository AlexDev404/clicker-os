/********* debug.c ************************************************************
 ** BUT: Permettre l'affichage de messages de mise au point sous certaines   **
 **      condition (par exemple, en filtrant les messages selont leur source)**
 **      Le module DEBUG effectue aussi une trace des appels de fonctions    **
 **      (suivis par ENTER et LEAVE) et permet de fournir de plus amples ren-**
 **      -seignements en cas de CRASH.                                       **
 **--------------------------------------------------------------------------**
 ** REMARQUE: on estime que les appels à ENTER fournissent des pointeurs vers**
 **           des chaînes VALIDES, ce qui est généralement le cas.           **
 **--------------------------------------------------------------------------**
 ** Initial Release: PYPE - a long time ago                                  **
 ** Last Change    : PYPE -12-12-99 - indent()/unindent() added              **
 **                  PYPE -04-03-00 - add a "boolean" debug.                 **
 **                  PYPE -09-04-00 - full backtrace if required             **
 **                  PYPE -18-06-00 - "%" allowed in signs                   **
 ** Last Debug     : PYPE -12-12-99 - fatal corrected (when no trace avl.)   **
 **                  PYPE -21-05-00 - "boolean" corrected                    **
 *****************************************************************************/
#define __DEBUG_C__

#include <stdarg.h>
#include <errno.h>
#include "global.h"




extern int errno;
extern const char *const sys_errlist[];
//====== VARIABLES ===========================================================
int DbStk[DEBUGMAXDEPTH];    /* pile pour conserver les masques de debug */
char *DbNam[DEBUGMAXDEPTH];  /* pile contenant les noms des fonctions    */
int DbTop=0;

FILE *stdebug=NULL,*stdbin=NULL;

int DbMsk=DBMAIN|DBSUB;           /* masque de reception des erreurs */
int DbLvl=5;                            /* niveau maximal de debug souhaite */
int DbPid=0;                            /* 1 pour forcer l'affichage du PID */
int DbNewLine=1;                        /* flag "nouvelle ligne" */
char *NOTRACE="<NO TRACE AVAILABLE>";


void indent()
{ 
  int __cnt; 
  fprintf(stdebug,"\n");
  for (__cnt=0;__cnt<DbTop;__cnt++) 
    fprintf(stdebug,"  ");
  DbNewLine=1;
}
void unindent()                                    
{                               
  int __cnt;             
  for (__cnt=0;__cnt<DbTop;__cnt++)
    fprintf(stdebug,"\b\b");
}
     

//===========================================================================
//  Signaler l'entrée dans une procédure: affiche le nouveau niveau de DEBUG
//  et le nom de cette procédure.
//===========================================================================
void enter(int mask, char *name)
{ 
  DbTop++;
  if (DbTop<DbLvl) {
    if((mask & DbMsk)==mask) {
      if (!DbNewLine) { DbTop--; indent(); DbTop++; }
      fprintf(stdebug,"%d: Entering [%s]",DbTop,name);
      indent();
    }
    DbNam[DbTop]=name;   // store the function name
    DbStk[DbTop]=mask;   // store the current mask
  }
}

//===========================================================================
//  Signaler la sortie d'une procédure.
//===========================================================================
void leave()
{ 
  int i;
  if (DbLvl>0 && DbTop<DbLvl && ((DbStk[DbTop] & DbMsk)==DbStk[DbTop])) {
    DbTop--;
    if (!DbNewLine) indent(); 
    else fprintf(stdebug,"\b\b");
    fprintf(stdebug,"%d: [%s] done.",DbTop+1,DbNam[DbTop+1]);
    indent();
  }
  else DbTop--;
}
//===========================================================================
//  Signaler la sortie d'une procédure.
//===========================================================================
int intleave(int r)
{ 
  int i;
  if (DbLvl>0 && DbTop<DbLvl && ((DbStk[DbTop] & DbMsk)==DbStk[DbTop])) {
    DbTop--;
    if (!DbNewLine) indent(); 
    else fprintf(stdebug,"\b\b");
    fprintf(stdebug,"%d: [%s] done, return code %i.",DbTop+1,DbNam[DbTop+1],r);
    indent();
  }
  else DbTop--;
  return r;
}
//===========================================================================
//  Sous-procédure de SIGN: Afficher le contenu du fichier DESC.
//===========================================================================
void dump_file(FILE *desc,int pos)
{  
  static char buffer[128];
  int oldpos=ftell(desc);
  
  fseek(desc,pos,SEEK_SET);
  if (fgets(buffer,128,desc))
    dump_array(strlen(buffer),buffer,'c');
  fseek(desc,oldpos,SEEK_SET);
}

//===========================================================================
//   Sous-procedure de SIGN. Afficher un tableau de NB éléments situé à 
//   partir de l'adresse POS et de type TYPE (caractères ou entiers)
//===========================================================================
void dump_array(int nb,void *pos,char type)
{  int j;

   switch(type) {
   case 'i': {
     int *ptr=pos;
     for (j=0;j<nb;j++) {
       fprintf(stdebug,"%6d ",*ptr);
       ptr++;
     }
   }
   break; 
   case 'c': {
     unsigned char *ptr=pos;
     for (j=0;j<nb;j++) {
       if (*ptr>=32 && *ptr<128) fprintf(stdebug,"%c  ",*ptr);
       else if (*ptr>=128) fprintf(stdebug,"%2x",*ptr);
       else if (*ptr<16) fprintf(stdebug,"&%1x",*ptr);
       else fprintf(stdebug,"$%1x",(*ptr)-16);
       ptr++;
     }
   }
   break;   
   default:
     for (j=0;j<nb;j++)
       fprintf(stdebug,"# ");
   }
}

//===========================================================================
//   Afficher un message de mise au point. Le format de ce message est 
//   analogue aux messages traités par printf.
//===========================================================================
void sign(char *s,...)
{ va_list para;              /* pointeur d'acces aux parametres de l'appel */
  char t;                   /* caractere-tampon */

  va_start (para,s);

  if (DbTop<DbLvl && ((DbStk[DbTop] & DbMsk)==DbStk[DbTop])){
    if (DbPid)
    fprintf(stdebug,"[%d] :",DbPid);
    
    while (t=*s){
      if (t=='%'){
	switch(*(s+1)){
	case '%':
	  fprintf(stdebug,"%%");
	  s+=2;
	  break;
	case 'c':
	  fprintf(stdebug,"%c",va_arg(para,char));
	  s+=2;
	  break;
	case 'i':                      /* integer */
	  fprintf(stdebug,"%d",va_arg(para,int));
	  s+=2;
	  break;
 	case 'x':                      /* integer */
	  fprintf(stdebug,"%x",va_arg(para,int));
	  s+=2;
	  break;
	case 's': {
	  char *str=(char *)va_arg(para,char*);
	  fprintf(stdebug,"%s",str?str:"<nil>");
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
	case 'f':  /* show a line of a file : file - position in file */
	  { FILE *desc=(FILE *)va_arg(para,FILE *);
	    int pos=(int)va_arg(para,int);
	    dump_file(desc,pos);
	    s+=2;
	    break;
	  }
	case 'b': /* "%b",val,s1,s2 : if val show(s1) else show(s2) */
	  {
	    int v=va_arg(para,int);
	    char *s1=(char *)va_arg(para,char *);
	    char *s2=(char *)va_arg(para,char *);
	    if (v) fprintf(stdebug,"%s",s1);
	    else fprintf(stdebug,"%s",s2);
	    s+=2;
	    break;
	  }
#ifdef _ENHANCED_
	  /* BitFields "%B",valeur,structure d'infos */
	case 'B':
	  {
	    int v=va_arg(para,int);
	    debugEnum *e=(debugEnum *)va_arg(para,void*);
	    
	    if (e) {
	      for(;e && v && e->value;e++)
		if (v&e->value) {
		  v=v&(~e->value);		  
		  fprintf(stdebug,v?"%s|":"%s",e->name);
		  
		}
	      if (v) fprintf(stdebug,"%x",v);
	    }
	    else fprintf(stdebug,"%x",v);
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
	      if (e->name) fprintf(stdebug,"%s",e->name);
	      else fprintf(stdebug,"%d",value);
	    }
	    else fprintf(stdebug,"%d",value);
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
		fprintf(stdebug,"structure %s @ %x:",template->name,record);
	      else
		fprintf(stdebug,"structure <noname> @ %x:",record);
	    }
	    else {
	      if (!record)
		fprintf(stdebug,"<nil>");
	      else 
		fprintf(stdebug,"<invalid template>");
	      s+=2;
	      break;
	    }
	    for (i=0;i<template->nb;i++) {
	      void *field=template->fields[i].offset+record;
	      sign("\n");
	      fprintf(stdebug,"  %s= ",template->fields[i].name);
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
		fprintf(stdebug,"#UNKNOWN#FIELD#");
	      }
	    }
	    s+=2;
	    break;
	  }
#endif	  
#ifdef _NETWORK_
	case 'n':  /* show a Network stuff. */
	  { 
	    switch (*(s+2)) {
	    case 'a': { /* show a Network Address */
	      in_addr_t ip;
	      ip=(in_addr_t)va_arg(para,in_addr_t);
	      fprintf(stdebug,"%s",inet_ntoa(*((struct in_addr*)&ip)));
	      s+=3;
	      break;
	    }
	    case 's': { /* show a Shared Item */ 
	      shrHeader *it;
	      it=(shrHeader *)va_arg(para,shrHeader *);
	      if (!it) fprintf(stdebug,"<void>");
	      else {
		fprintf(stdebug,"shmo");
		switch (it->objclass) {
		case SHMOSCLASS: fprintf(stdebug,"SET");
		  break;
		case SHMODEFAULT: fprintf(stdebug,"ITEM");
		  break;
		default: {
		    int i;
		    int t=it->objclass;
		    for(i=0;i<4;i++) {
		      fprintf(stdebug,"%c",t%256);
		      t>>8;
		    };
		    break;
		  }
		}
		s+=3;
		fprintf (stdebug,"%x",it);
	      }
	      break;
	    }
	    default:
	      fprintf(stdebug,"#");
	      s++;
	      break;
	    }
	    break;
	  }
#endif	    
	default:      
	  fprintf(stdebug,"#");
	  s++;
	  break;
	}
	DbNewLine=0;     // on a écrit sur cette ligne !
      }
      else {
	if (t=='\n') {
	  indent();
	  /*
	  fprintf(stdebug,"\n");
	  for(i=0;i<DbTop;i++) fprintf(stdebug,"  "); */
	  s++;
	}
	else {  
	  fprintf(stdebug,"%c",t);
	  s++;
	  DbNewLine=0;
	}
      }
    }
  }
}



//===========================================================================
//   attendre la pression d'une touche
//===========================================================================
void anykey(void)
{  
  if (DbTop<DbLvl && ((DbStk[DbTop] & DbMsk)==DbStk[DbTop])) {
    if (DbPid) fprintf(stdebug,"[%d] :",DbPid);
    if(!DbNewLine) fprintf(stdebug,"\n");
    else unindent();
    fprintf(stdebug,"<any key>");
    getc(stdbin?stdbin:stdin);
    indent();
  }
} 

//===========================================================================
//   terminaison anormale du programme.
//===========================================================================
void error(char *cause)
{
  char *location;
  int l=(DbTop<DbLvl)?DbTop:DbLvl;
  location=(DbNam[l])?DbNam[l]:NOTRACE;

  fprintf(stderr,"\nError in %s : %s\a\n",
	  location,
	  cause);
  fflush(stderr);
  exit(-1);
}

void fatal(char *cause)
{
  char *location;
  int l=(DbTop<DbLvl)?DbTop:DbLvl;
  
  if (cause) {
    if (DbNam[l]) location=DbNam[l];
    else location=NOTRACE;
    fprintf(stderr,"\nFatal Error #%x \n(%s failed in %s) : %s\a\n",
	    errno,
	    cause,
	    location,
	    sys_errlist[errno]);
  }
  else {
    int i;

    fprintf(stderr,"\a\nBackTrace:");
    for(i=0;i<=l;i++)
      fprintf (stderr,"%i\t:%s\n",i,DbNam[i]?DbNam[i]:NOTRACE);
  }
  fflush(stderr);
  //  HndExit();
  exit(errno);
};


