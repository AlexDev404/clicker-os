/************************************************************************
 ** Gestion des chaînes de caractères                                  **
 **--------------------------------------------------------------------**
 ** But: Permettre d'écrire dans des "fichiers" de caractères des      **
 **      morceaux de traductions générés par des méthodes "alternative"**
 ************************************************************************/
#include "global.h"
#include "tank.h"


tnkChunk tnkFirstChunk;
tnkChunk *tnkCurrChunk=&tnkFirstChunk;
int tnkLastpos=0;
extern FILE *echo;

//-----------------------------------------------------------------------
// tnkInit: préparer l'utilisation du module
void tnkInit(void){
  enter(DBSTORE,"tank::init");
  memset(tnkFirstChunk.data,EOT,TANKCHUNKSIZE-1);
  leave();
}

//-----------------------------------------------------------------------
// tnkWhere: récupérer la position actuelle dans le Tank.
char *tnkWhere(void)
{
  if (echo) fprintf(echo,"-->\n");
  return tnkCurrChunk->data+tnkLastpos;
}

char *tnkPasteChar(char str,char *dst)
{
  if (tnkLastpos==TANKCHUNKSIZE-1) {
    tnkChunk *new=(tnkChunk *)palloc(sizeof(tnkChunk),1);
    sign("last=%i max=%i",tnkLastpos,TANKCHUNKSIZE);
    sign("adding one new chunk of datas @ %x...",new);
    *dst=0;
    
    memset(new,EOT,TANKCHUNKSIZE-1);
    tnkCurrChunk->next=new;
    tnkCurrChunk=new;
    dst=new->data;
    tnkLastpos=0;
    sign("ready to go on.(last=%i)\n",tnkLastpos);
    //    anykey();
  }      
  *dst=str;
  return dst;
}


//-----------------------------------------------------------------------
// tnkPaste: placer une chaîne sur le tank. (terminée par un \0 qui est
//           ignoré).
void tnkPaste(char *str)
{
  char *dst=tnkCurrChunk->data+tnkLastpos;
  enter(DBSTORE,"tank::paste");
  
  if (echo) fprintf(echo,"%s",str);
  while (*str) {
    dst=tnkPasteChar(*str,dst);
    dst++; 
    str++;
    tnkLastpos++;
  }
  /*  tnkPasteChar(EOT,dst);
      tnkLastpos++;*/
  leave();
}

//-----------------------------------------------------------------------
// tnkRead:  lire un texte venant du tank. La lecture s'arrète au 
//           caractère EOT. On suppose que le dernier caractère d'un 
//           tank est '\0' et que c'est le SEUL caractère à 0. 
void tnkRead(char *start,FILE *out)
{
  char *c=start;
  enter (DBSTORE,"tank::read");
  while (*c!=EOT) {
    if(*c) {
      fprintf(out,"%c",*c);
      c++;
    } else {
      c++;
      c=*((char **)c);
      sign("next chunk @ %x",c);
      if (!c) error("unexpected end of text");
    }
  }
  leave();
}
