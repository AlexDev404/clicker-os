/******** mem.c *********************************************************
 ** objet memoire implmente pour les arbres binaires.                  **
 ** ce sont des boites contenant des enregistrement ayant tous la meme **
 ** taille                                                             **
 **--------------------------------------------------------------------**
 ** Initial Release : KRIS (last year)                                 **
 ************************************************************************/
#define DEFBSIZE 256 
#include <stdlib.h>
#include <stdio.h>


typedef struct memObj memObj;
struct memObj {
  struct box *fBox;
  int rln;   // taille enregistrement
  int bSize; // nb enr / boite
  struct box * fFree;
};


struct box {
  struct box *nxt;
};



/*  -----------------------------------------------------
   ajoute une nouvelle boite pouvant contenir des enr
 -------------------------------------------------------- */
struct box* newBox(memObj *obj)
{
  struct box *new;
  struct box *pos,*prev;
  int i;
 
  pos=obj->fBox;
  obj->fBox=(struct box *)malloc(obj->rln*obj->bSize+sizeof(struct box));
  if(!obj->fBox) fatal("not enough memory!");
  obj->fBox->nxt=pos;
  
  prev=obj->fBox+1;
  prev->nxt=obj->fFree;

  pos=prev+((obj->rln)>>2);
  for (i=1;i<obj->bSize;i++) {
    pos->nxt=prev;
    prev=pos;
    pos=pos+(obj->rln>>2);
  }

  obj->fFree=prev;
}



/*  -----------------------------------------------------
   alloue un nouvel espace. Si plus d'emplacement dispo,
   on cree une nouvelle boite
 -------------------------------------------------------- */
void *mallB(memObj *obj)
{
  struct box *new;
  int i;


  if (obj->fFree==NULL) newBox(obj);   

  new=obj->fFree;
  obj->fFree=new->nxt;
  return new;
}



/*  -----------------------------------------------------
   libere une boite pour usage futur
 -------------------------------------------------------- */
void freeB(memObj *obj,void *ptr) 
{
  struct box * rel=ptr;
  rel->nxt=obj->fFree;
  obj->fFree=rel;
}



/*  -----------------------------------------------------
   renvoit un nouvel objet memoire. 
   rln est la taille d'un enr & bSize, le nbr d'enr / boite
 -------------------------------------------------------- */
memObj *newMemObj(int rln,int bSize)
{
  memObj *new=(memObj *)malloc(sizeof(memObj));
  new->rln=((rln+3)>>2) << 2;  // pour multiples de 4 octects
  if (bSize==0) bSize=DEFBSIZE;
 
  new->bSize=bSize;
  new->fBox=NULL;
  new->fFree=NULL;

  return new;
}


/*  -----------------------------------------------------
   libere l'objet memoire ainsi que toutes les boites...
 -------------------------------------------------------- */
void *freeMemObj(memObj *obj)
{
  struct box *nxt,*del;
  del=obj->fBox;
  sign("deleting box\n");
  while (del!=NULL) {
    sign(".");
    nxt=del->nxt;
    free(del);
    del=nxt;
  }
  sign("\n");
  free(obj);
}


