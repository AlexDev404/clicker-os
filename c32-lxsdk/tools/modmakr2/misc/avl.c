/******** avl.c *********************************************************
 ** see the translated sources from kernel.
 ** ------------------------------------------------------------------ **
 ** implementation des arbres binaires AVL. L'algorithme comprehensible**
 ** se trouve dans la pluspart des bouquin d'algorithmique -> je ne    **
 ** vais pas passer ma vie a expliquer le code. C'est du code compact. **
 ** On utilise un objet memoire pour l'allocation des noeud, ce qui    **
 ** evite d'etre dependant de l'implementation de malloc/free          ** 
 **--------------------------------------------------------------------**
 ** avlTree * newTree(int rln,int kPos,int kln,                        **
 **                        int (*cmp)(void *,void *,int))              **
 ** void freeTree(avlTree *tree)                                       **
 ** avlNode * findRec(avlTree *tree,void *key);                        **
 ** int addRecord(avlTree *tree,void *src);                            **
 ** int delRecord(avlTree *tree,void *key);                            **
 ** avlNode * findBof(avlTree *tree);                                  **
 ** avlNode * findEof(avlTree *tree);                                  **
 ** avlNode *findNxt(avlTree *tree,avlNode *ptr);                      **
 ** avlNode *findPrv(avlTree *tree,avlNode *ptr);                      **
 ** void * rRead(avlTree *tree,avlNode *ptr);                          **
 ** int cmpChar(void *a,void *b,int maxLng);                           **
 ** int cmpUInt(void *a,void *b,int maxLng);                           **
 **--------------------------------------------------------------------**
 ** Initial Release : KRIS (last year)                                 **
 ************************************************************************/
#define GLOBAL_NODEBUG
#include "global.h"
#include "avl.h"


/*  -----------------------------------------------------
  Alloue un nouveau noeud....
 -------------------------------------------------------- */
avlNode * newNode(avlTree * tree)
{
  avlNode * node=(avlNode *)mallB(tree->mem);

  node->fils[0]=tree->nulNode;
  node->fils[1]=tree->nulNode;
  return node;  
}

/*  -----------------------------------------------------
  libere memoire occupee par l'arbre.
  detruit tous les enregistrememnt, le noeud fantome &
  libere la place occupee par la structure de controle
 -------------------------------------------------------- */
void freeTree(avlTree *tree)
{
  printf("deleting tree\n");
  freeMemObj(tree->mem);
  free(tree->nulNode);
  free(tree);
}

/*  -----------------------------------------------------
  a pour but de creer un nouvel arbre. Pour ce faire,
  on initialise certaines valeurs et on cree un noeud
  fantome qui servira a alleger le code. cmp est
  un pointeur vers une fonction de comparaison....
 -------------------------------------------------------- */
avlTree * newTree(int rln,int kPos,int kln,int (*cmp)(void *,void *,int))
{
  avlTree *newTree=(avlTree *)malloc(sizeof(avlTree));
  int i;
 
  enter(DBMISC|DBSTORE,"New Tree");
  sign("* creating info structure\n");
  newTree->nfo.kPos=kPos;
  newTree->nfo.kln=kln;
  newTree->nfo.rln=rln;
  newTree->mem=newMemObj(sizeof(avlNode),0);
  
  /* initialise noeud racine */
  /*  newTree->nulNode=(avlNode *)mallB(newTree->mem);*/
  sign("* Initialisation du noeud-racine\n");
  newTree->nulNode=(avlNode *)calloc(sizeof(avlNode),1);

  
  newTree->nulNode->fils[0]=newTree->nulNode;
  newTree->nulNode->fils[1]=newTree->nulNode;
  newTree->nulNode->pere=newTree->nulNode;     // valeur sans importance
  newTree->nulNode->data=(char *)calloc(rln,sizeof(char));  // it's a LeafNode
 
  newTree->cmp=cmp;
  leave();
  return newTree;
}

/*  -----------------------------------------------------
  compare deux chaines avec une lng max;  
  attention: une fonction de comparaison doit:
  - renvoye un nombre negatif si a<b
  - comparer des clefs et pas des noeuds!
  - un nb positif si a>b
  - et admettre NULL plus petit que tout!!!
 -------------------------------------------------------- */

/* CmpChar: deux chaînes de taille N sont testées sur N caractères */
int cmpChar(void *a,void *b,int maxLng) 
{
  char *aa=a;
  char *bb=b;
  int i=1;

  enter(DBMISC|DBSTORE,"compare Chars");
  sign("cmp %s with %s (max = %i)",a,b,maxLng);
  for (;*aa==*bb;aa++,bb++)
    if (i++==maxLng) {leave(); return 0;}
  sign("%c,%c : %b !",*aa,*bb,*aa-*bb,"different","same");
  leave();
  return *aa-*bb;
}

/* cmpStr: deux chaînes sont testées jusqu'à '\0' */
int cmpStr(void *a,void *b,int maxLng) 
{
  char *aa=a;
  char *bb=b;
  int i=1;

  enter(DBMISC|DBSTORE,"compare Chars");
  sign("cmp %s with %s (max = %i)",a,b,maxLng);
  for (;*aa==*bb;aa++,bb++)
    if (i++==maxLng || *aa=='\0') {leave(); return 0;}
  sign("differents !");
  leave();
  return *aa-*bb;
}


int cmpUInt(void *a,void *b,int maxLng)
{
  return *(unsigned int *)a-*(unsigned int *)b;
}

/*  -----------------------------------------------------
   recherche dans un arbre binaire....
   val est un pointeur sur la cle dans l'enr
 -------------------------------------------------------- */
avlNode * avlSearch(avlTree * tree,void * val)
{
  char *key=val;
  avlNode *p=tree->nulNode->fils[1];  // noeud courant...
  int c;  // resultat comparaison
  

  int kPos=tree->nfo.kPos;  // pour eviter longues lignes de codes
  int kln=tree->nfo.kln;    // en attendant que je trouve with...
  
  enter(DBMISC|DBSTORE,"avl Search");
  while (p!=tree->nulNode && (c=tree->cmp(key,p->data+kPos,kln))!=0) {
    sign("current node : %x",p);
    tree->nulNode->pere=p;  // pour savoir le pere noeud courant
    p=p->fils[c>0];  
  }

  leave();
  return p;
}


/*  -----------------------------------------------------
   liste des enr dans mon bel arbre....
 -------------------------------------------------------- */
void printTreeRec(avlTree *tree,avlNode *node)
{
  int i;

  if (node==tree->nulNode) return;
  printTreeRec(tree,node->fils[0]);
  /*printf("[");for (i=0;i<tree->nfo.rln;printf("%c",*(node->data+i++)));printf("]\n");*/

  sign("[%i]  %i\n",*(int *)node->data,node->bal);
  printTreeRec(tree,node->fils[1]);
}

void printTree(avlTree *tree) 
{
  printTreeRec(tree,tree->nulNode->fils[1]);
}


/*  -----------------------------------------------------
    ajoute ou retire un noeud de l'arbre...
    add=1 -> ajoute sinon retire 
 -------------------------------------------------------- */
int avlOp(avlTree *tree,void * rec,char add) 
{
  avlNode *pn,*pw; /* pn: noeud courant; pw: pere */
  avlNode *x,*y,*gf;
  avlNode *f[2];
  

  int kPos=tree->nfo.kPos;  // pour eviter longues lignes de codes
  int kln=tree->nfo.kln;    // en attendant que je trouve with...
  int i;
  
  char d1,d2;
  char *val;

  enter(DBMISC|DBSTORE,"avl Op");

  val=(char *)(rec+kPos);

  pn=avlSearch(tree,val);
  pw=tree->nulNode->pere;

  if (pn==tree->nulNode && add==1) {    /* noeud existe pas et on veut l'ajouter */
    sign("add a node\n");
    pn=newNode(tree);   /*  cree un nouveau noeud dans l'arbre */
    pn->pere=pw;        /*  le lie a son pere & lie les donnees */
    pn->bal=0;
    pn->data=rec;

    pw->fils[tree->cmp(pn->data+kPos,pw->data+kPos,kln)>0]=pn;
  } else if (pn!=tree->nulNode && add==0) { /*   noeud existe & on efface */
    sign("remove a node\n");
    y=pn;
    
    /*   si noeud a deux fils, on recherhe le pgpp */
    if (pn->fils[0]!=tree->nulNode && pn->fils[1]!=tree->nulNode) {
      y=y->fils[0];
      while (y->fils[1]!=tree->nulNode) y=y->fils[1];
    }
    
    /*   x va pointer vers le seul fils de y */
    x=y->fils[y->fils[0]==tree->nulNode];
    y->pere->fils[y!=y->pere->fils[0]]=x;  /*  le ptr de mon pere vers moi devient */
                                           /*  ptr vers seul fils (eventuel) */
    
    if (x==tree->nulNode) pw=y; else pw=x;
    val=pw->data+kPos;
    pw=pw->pere;
    
  } else {
    sign("invalid operation");
    leave();
    return -1;
  }
  sign("balancing");

  while (pw!=tree->nulNode) {
    d1=(tree->cmp(val,pw->data+kPos,kln)<0)^add;
    d2=1 << d1;
    sign(".");
    if (pw->bal==0) {
      pw->bal=d2;
      if (add==0) break;
    } else if (d2==pw->bal) {
      
      f[d1]=pw->fils[d1];
    
      if ((f[d1]->bal | d2)!=d2) {  /* double rotation */
	f[d1^1]=pw;
	gf=f[d1]->fils[d1^1];

	gf->pere=pw->pere;

	for (i=0;i<2;i++) {
	  f[i]->pere=gf;
	  gf->fils[i]->pere=f[i];
	  f[i]->fils[i^1]=gf->fils[i];
	  gf->fils[i]=f[i];
	  f[i]->bal=0;
	}
	
	if (gf->bal!=0) {
	  f[gf->bal & 1]->bal=gf->bal ^ 3;
	  gf->bal=0;
	}
      } else {    /* simple rotation */
	gf=f[d1];
	pw->bal=pw->bal-gf->bal;
	if (gf->bal==0) gf->bal=d2^3; else gf->bal=0;

	gf->pere=pw->pere;
	pw->pere=gf;
	gf->fils[d1^1]->pere=pw;
	
	pw->fils[d1]=gf->fils[d1^1];
	gf->fils[d1^1]=pw;
      }
      
      pw=gf;
      
      if (tree->cmp(pw->data+kPos,pw->pere->data+kPos,kln)<0) pw->pere->fils[0]=pw;
      else pw->pere->fils[1]=pw;
      
      if ((gf->bal==0)==add) break;
    } else {
      pw->bal=0;
      if (add==1) break;
    }
    
    pw=pw->pere;
  }
  sign("done\n");
  if (add==0) {
    x->pere=y->pere;
    if (y!=pn) pn->data=y->data;
    freeB(tree->mem,y);
  }
  leave ();
  return 0;
}


avlNode *seekNxtPrv(avlTree *tree,avlNode *ptr,int nxt)
{
  avlNode *pere;
  
  if (ptr==NULL) return NULL;
  if (nxt) enter(DBMISC|DBSTORE,"seek next");
  else enter(DBMISC|DBSTORE,"seek prev");
  if ((ptr->fils[nxt])!=tree->nulNode) {
    ptr=ptr->fils[nxt];
    pere=ptr;
    while (ptr!=tree->nulNode) {
      pere=ptr;
      ptr=ptr->fils[nxt^1];
    }
    leave();
    return pere;
  }
  
  pere=ptr->pere;
  while (ptr==pere->fils[nxt] && pere!=tree->nulNode) {
    ptr=pere;
    pere=pere->pere;
  }
  leave();
  return pere==tree->nulNode ? NULL : pere;
}


/*   -----------------------------------------------------------   */
/*           A P I  -  S E R V I C E S    F O U R N I S            */
/*   -----------------------------------------------------------   */


// ------------------------------------------------------------------ //
// ajoute un enregistrement dans tree. src est un pointeur sur        //
// l'enregistreement que l'on ajoute                                  //
// ------------------------------------------------------------------ //
int addRecord(avlTree *tree,void *src)
{
  return avlOp(tree,src,1);
}


// ------------------------------------------------------------------ //
// supprime un enregistrement de tree.... rec est un pointeur sur     //
// les donnees de l'enregistrement que l'on efface. uniquement key    //
// a de l'importance                                                  //
// ------------------------------------------------------------------ //
int delRecord(avlTree *tree,void *rec)
{
  return avlOp(tree,rec,0);
}


// ------------------------------------------------------------------ //
// recherche d'un noeud dans un arbre binaire. key est un pointeur    //
// vers la cle que l'on recherche                                     //
// ------------------------------------------------------------------ //
avlNode * findRec(avlTree *tree,void *key)
{
  avlNode *noeud;
  noeud=avlSearch(tree,key);

  return noeud==tree->nulNode?NULL:noeud;
}


// ------------------------------------------------------------------ //
//  se tape au debut de tree ....                                     //
// ------------------------------------------------------------------ //
avlNode * findBof(avlTree *tree)
{
  avlNode *t,*pere;
 
  tree->lastseen=tree->nulNode;
  t=tree->nulNode->fils[1];
  pere=t;
  while (t!=tree->nulNode) {
    pere=t;
    t=t->fils[0];
  }
  return pere==tree->nulNode ? NULL : pere; 
}


// ------------------------------------------------------------------ //
// se tape a la fin de tree                                           //
// ------------------------------------------------------------------ //
avlNode * findEof(avlTree *tree)
{
  avlNode *t,*pere;
 
  t=tree->nulNode->fils[1];
  pere=t;
  while (t!=tree->nulNode) {
    pere=t;
    t=t->fils[1];
  }
  return pere==tree->nulNode ? NULL : pere; 
}


// ------------------------------------------------------------------ //
// renvoit le noeud suivant dans tree; NULL si c'est le dernier       //
// ------------------------------------------------------------------ //
avlNode *findNxt(avlTree *tree,avlNode *ptr)
{
  return tree->lastseen=seekNxtPrv(tree,ptr,1);
}


// ------------------------------------------------------------------ //
//  et ca vers le precedent...                                        //
// ------------------------------------------------------------------ //
avlNode *findPrv(avlTree *tree,avlNode *ptr)
{
   return tree->lastseen=seekNxtPrv(tree,ptr,0);
}

// ------------------------------------------------------------------ //
// renvoit pointeur sur le champ data d'un enregistrement             //
// ------------------------------------------------------------------ //
void * rRead(avlTree *tree,avlNode *ptr)
{
  return ptr->data;
}

