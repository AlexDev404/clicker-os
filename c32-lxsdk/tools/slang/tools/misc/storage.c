/****** STORAGE *************************************** storage.c **
 ** Assurer la conservation des informations sur les classes et   **
 ** les symboles et permettre un accès rapide sur ces éléments.   **
 **---------------------------------------------------------------**
 ** La technique choisie est l'utilisation d'une hashtable recen- **
 **-sant les n° de classe/symbole correspondant à une clé donnée. **
 ** Ceci permet de gagner du temps lorsque les noms deviennent    **
 ** longs (moins de comparaison de chaîne).                       **
 **---------------------------------------------------------------**
 ** Initial Release: Pype 21/11/99                                **
 *******************************************************************/

#include "global.h"
#include "storage.h"


struct Halias ClassHTbl[HASHSIZE];
struct Halias SymbolHTbl[HASHSIZE];


// trouver la clé de hashage correspondant à un nom)
int Hash(char *name)
{
  int len=strlen(name);
  unsigned int val=0;
  unsigned int *als=(int *)name;
  unsigned int i=1;
  
  enter(DBSTORE|DBMISC,"hash");
  sign("[%s]",name);
  while (len>=4) {
    val+=*als;
    als++;
    len-=4;
    name+=4;
    sign("o");
  }
  
  while (len>0) {
    val+=i*((*name>0)?*name:256+*name);
    i*=256;
    name++;
    sign(".");
    len--;
  }

  sign("%i",val);
  val=((val*val)>>((INTBITW-HASHBITW)/2))&(HASHSIZE-1);
  sign(" H=%i",val);
  leave();
  return val;
};
  
// chercher dans la liste d'alias LST un indice de TBL qui correspondrait
//    effectivement avec NAME (TBL[v]=NAME) 
int aliasFind(struct Halias *lst,char *TBL[],char *name)
{
  enter (DBSTORE|DBMISC,"alias find");
  while (lst){
    if (strcmp(name,TBL[lst->id])==0){
      sign("found match for %i",lst->id);
      leave();
      return lst->id;
    }
    else 
      lst=lst->next;
    sign(".");
  }
  sign("no match found");
  leave();
  return 0;
};

// ajouter un alias pour ID dans la liste d'alias LST.
// on peut detecter le cas ou lst ne contient pas d'information en 
// verifiant si LST->ID=0.
// Vu qu'ici, le premier element de la liste d'alias est non-vide,
// on place notre nouvel élément en DEUXIEME position ;-)
void aliasCreate(struct Halias *lst,ushort id)
{
  struct Halias *me;

  enter(DBSTORE|DBMISC,"Create Alias");
  if ((!lst->id) && (!lst->next))
    lst->id=id;
  else {
    me=(struct Halias *)calloc(sizeof(struct Halias),1);
    me->id=id;
    me->next=lst->next;
    lst->next=me;
  }
  leave();
}
// Trouver une classe portant un nom donné. Si cette classe n'existe pas,
//   on la crèe 
int classFind(char *name)
{
  int idx,h;
  
  enter(DBSTORE,"FindClass");
  h=Hash(name);
  sign("looking in alias[%i] for %s",h,name);
  idx=aliasFind(&(ClassHTbl[h]),SynClass,name);
  if (idx) sign("match with class n°%i",idx);
  else {
    sign("no match. Creating class n°%i",NbClass);
    idx=NbClass;NbClass++;
    aliasCreate(&(ClassHTbl[h]),idx);
    SynClass[idx]=(char *)calloc(1,strlen(name)+1);
    strcpy(SynClass[idx],name);
    Rulez[idx]=NULL;
  }
  leave();
  return idx;
}
    

// Trouver un symbole portant un nom donné. Si ce symbole n'existe pas,
//   on le crèe 
int symbolFind(char *name)
{
  int idx,h;
  
  enter(DBSTORE,"Find Symbol");
  h=Hash(name);
  sign("looking in alias[%i] for %s",h,name);
  idx=aliasFind(&(SymbolHTbl[h]),TermSym,name);
  if (idx) sign("match with symbol n°%i",idx);
  else {
    sign("no match. Creating symbol n°%i",NbSymbol);
    idx=NbSymbol;NbSymbol++;
    aliasCreate(&(SymbolHTbl[h]),idx);
    TermSym[idx]=(char *)calloc(1,strlen(name)+1);
    strcpy(TermSym[idx],name);
  } 
  leave();
  return idx;
}


  



