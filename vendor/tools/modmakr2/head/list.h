#ifndef __KOLIST_H
#define __KOLIST_H
typedef struct koList{
  struct koList *next;
  ulong data;
} koList;

//! ajoute un élément en tête d'une liste, retourne la nouvelle liste.
static __inline__
koList *lCons(ulong item, koList* l)
{
  koList *me=(koList *)calloc(sizeof(koList),1);
  me->next=l;
  me->data=item;
  return me;
}

//! détruit complètement une liste.
static __inline__
void lDiscard(koList *l)
{
  koList *t;
  for (;l;l=t) {
    t=l->next;
    cfree(l);
  }
}


static __inline__ ulong lCar(koList *l)
{
  return l->data;
}

static __inline__ koList* lCdr(koList *l)
{
  return l->next;
}
#endif
