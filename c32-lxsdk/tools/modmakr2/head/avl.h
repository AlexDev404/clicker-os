#ifndef __AVL_H
#define __AVL_H

#include "mem.h"


// Information générales sur les enregistrements de l'arbre
struct avlNfo {
  int kPos;  // position de la cle
  int kln;    // longueur de la cle
  int rln;    // longueur de l'enregistrement
};

// noeud d'arbre
typedef struct avlNode avlNode;
struct avlNode {
  avlNode * fils[2];  // fils...
  avlNode * pere;     // pointeur vers pere
  char bal;       // balnce du noeud courant
  char * data;    // pointeur vers donnees 
};

// arbre
typedef struct avlTree avlTree;
struct avlTree {
  struct avlNfo nfo;     
  memObj *mem;          // objet memoire associe
  int (*cmp)(void *,void *,int);   // fonction de comparaison de noeud
  avlNode *nulNode;                // noeud fantome
  avlNode *lastseen;               // dernier noeud vu ds une recherche.
};


int cmpChar(void *a,void *b,int maxLng);
int cmpUInt(void *a,void *b,int maxLng);
int cmpStr(void *a,void *b,int maxLng);
void printTree(avlTree *tree);
int avlOp(avlTree *tree,void * rec,char add);


avlTree * newTree(int rln,int kPos,int kln,int (*cmp)(void *,void *,int));
void freeTree(avlTree *tree);
avlNode * findRec(avlTree *tree,void *key);
int addRecord(avlTree *tree,void *src);
int delRecord(avlTree *tree,void *key);
avlNode * findBof(avlTree *tree);
avlNode * findEof(avlTree *tree);
avlNode *findNxt(avlTree *tree,avlNode *ptr);
avlNode *findPrv(avlTree *tree,avlNode *ptr);
void * rRead(avlTree *tree,avlNode *ptr);

#endif
