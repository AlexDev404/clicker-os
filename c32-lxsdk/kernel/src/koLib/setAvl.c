/* -- slang -- */
/******** avl.c *********************************************************
 ** binary balanced trees (AVL)                                        **
 **--------------------------------------------------------------------**
 ** I don't explain the theorics, just give some hints. Look your      **
 ** favourite Knuth book for detailed infos about balanced trees.      **
 **--------------------------------------------------------------------**
 ** Initial Release : KRIS (1999)                                      **
 ** Last Change: pype - 08.10.00 - Clicker way doing things            **
 **              pype - 24.10.00 - Cursors support                     **
 ** Last Debug : pype - 06.03.01 - cursors not correctly initialized   **
 ** pype - 09.05.01 - force "root->up=NULL" after deletion             **
 ** pype - 01.07.03 - root->up=NULL must check root!=NULL first        **
 ************************************************************************/
#include <sys/global.h>
#include <koLib/setavl.h>
#include <sys/kalloc.h>
#include <mem/cellman.h>
#include <koLib/cursor.h>
#include <slang.h>
#include "noexport.h"

/*=======================================================================
 * Changes made in this version
 *-----------------------------------------------------------------------
 * These trees are SET_COPY|SET_CALLER_ALLOC like, which means nodes
 * holds both datas, keys, and pointers. The caller will provide the 
 * node itself when calling ADD.
 *
 * Usually, nodes will be structures which first field is an AVL node...
 * The caller will provide required space for the AVL node structure
 *
 * We assume the comparison function will always use the first data byte 
 * address as a key pointer.
 */
  


static void _avlBalance(avlNode *from,avlNode *to,char add);
void* _avlSeek(avlTree* tree,void* key,avlNode **up,int *lastdir);

symbols group("koLib.set")
     export("avl")
//------------------------------------------------------------------------
//! class structure for AVL trees
/*! Defines virtual functions we will use and set caps.
 *///---------------------------------------------------------------------
avl_class
setAvlClass=avl_init(0,avlNew,avlKill,
		     SET_REFS|SET_SORTED|SET_FIND_N_MAP|SET_CALLER_ALLOC,
		     avlAdd, 
		     (avl_delMethod*)avlDel, 
		     avlFind, 
		     (avl_mapMethod*)avlMap);
end
end

// -----------------------------------------------------
//! AVL tree builder
/*! \param rln: record length
 *  \param kln: key length (within the record)
 *  \param cmp: comparison function
 *///----------------------------------------------------
avlTree * avlNew(int rln,int kln,int (*cmp)(void *,void *))
{
  avlTree *newTree;

  enter(DBMISC|DBSTORE,"avl::avl");
  newTree=(avlTree *)kalloc(KMEM_KERNEL,sizeof(avlTree));
  if (newTree) {
#ifdef __SHARED_SETS__
    kmutex m={0,0,0};
#endif
    sign("initializing...\n");
    newTree->_class=&setAvlClass;
#ifdef __SHARED_SETS__
    newTree->mutex=m;
#endif
    sign("* adding infos...\n");
    newTree->itemsize=rln;
    newTree->keysize=kln;

    sign("* Initialisation du noeud-racine\n");
    newTree->root=NULL;
    newTree->cursors=NULL;
    newTree->compare=cmp;
    newTree->nbitems=0;
  }
  leave();
  return newTree;
}


//  -----------------------------------------------------
//! AVL trees detroyer
/*!
  frees memory used by the tree.
  Note that if the tree is not yet empty, the nodes
  memory are left as their memory is controlled by caller.
*/// ----------------------------------------------------
void avlKill(avlTree *tree)
{
  enter(DBMISC|DBSTORE,"avl::~avl");

  kfree(tree);
  leave();
}

// -----------------------------------------------------
//! lookup in binary tree
/*! \param  val: pointer to the searched key
 *
 *///---------------------------------------------------
void* _avlSeek(avlTree* tree,void* key,avlNode **up,int *lastdir)
{
  avlNode *p=tree->root;  // current node (start).
  int c=AVL_TOLEFT;       // comparison result

  enter(DBMISC|DBSTORE,"avl Search");
  *up=NULL;
  while (p && (c=tree->compare(key,p->data))) {
    sign("current node : %x",p);
    *up=p;  // we need to know the current parent
    p->bal&=~AVL_DIR;
    p->bal|=(c>0)?AVL_TORIGHT:AVL_TOLEFT;
    sign("%c\n",c?((c>0)?'>':'<'):'!');
    // remember the followed direction
    p=p->son[(c>0)?1:0];
  }
  *lastdir=c;
  leave();
  return p;
}

//-------------------------------------------------------------------
//! looks for the key in the tree
/*! This function updates the "last direct-accessed node" pointer.
 *  If it should be used for further calls, i suggest you put both
 *  calls in a transaction so that you got sure it won't be modified.
 *///----------------------------------------------------------------
void * avlFind(avlTree *me,void *key)
{
  avlNode *p,*up;
  int ld;
  enter(DBMISC|DBSTORE,"avl::find");

  p=_avlSeek(me,key,&up,&ld);
  me->lastSeek=p;
  return xleave(void*,p);
}

// ------------------------------------------------------------------ 
//! adds a record in the tree...
/*! \param item: pointer to the added record
 * the virtual interface SETS of KOLIB has a field for the key, but 
 * here, the key lies within the record, so we NUL it ...
 */// ------------------------------------------------------------------ 
kStatus avlAdd(avlTree *tree,void *item,void *nul)
{
  avlNode *pn,*pw; 
  void *key;
  int lastdir; // direction took by the last seek

  enter(DBSTORE,"avl::add()");

  sign("searching in the tree...");
  key=(void*)((avlNode*)item)->data;
  pn=_avlSeek(tree,key,&pw,&lastdir);
  sign("found @%x, up @%x",pn,pw); 
  // pw = p,Ah(Bre du futur noeud.

  if (pn) {
    sign("key already present :(");
    return intleave(FAIL);
  }

  sign("add a node...");
  pn=(avlNode*)item;                 // current node = node to be added
  pn->son[0]=NULL;pn->son[1]=NULL;  // no sons
  pn->up=pw;                        // pw's son
  pn->bal=AVL_BALANCED;             // balanced
  if (pw)
  // re-balance
  {
    avlNode ghostNode={{tree->root,NULL},NULL,AVL_HEAVYRIGHT|AVL_TOLEFT};
    pw->son[lastdir>0]=pn;  
    tree->root->up=&ghostNode;
    _avlBalance(pw,&ghostNode,1);
    tree->root=ghostNode.son[0];
    tree->root->up=NULL;
  }
  else tree->root=pn;
  tree->nbitems++;
  sign("ok.\n");
  return intleave(SUCCESS);
}


// ------------------------------------------------------------------
//! removes the record from the tree
/*! \param rec: holds the key to be removed.
 *  If the record is found, its address is returned so that the 
 *  caller can release its memory if needed.
 */// ---------------------------------------------------------------
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) xleave(avlNode*,x) //#
avlNode* //#!type
avlDel(avlTree *tree,void *rec)
{ 
  avlNode ghostNode={{tree->root,NULL},NULL,AVL_HEAVYRIGHT|AVL_TOLEFT};

  avlNode *pn,*pw; // pn: current node , pw: parent node
  avlNode *x,*y;   // used during deletion
  avlNode *balStart; // node from which balancing should start
  int lastdir;    // last direction took on last seek
  enter(DBSTORE,"avl::del()");
  
  if (!tree->root) errsign(KERR_NOENT,"empty tree");
  tree->root->up=&ghostNode;

  sign("searching in the tree...");
  pn=_avlSeek(tree,rec,&pw,&lastdir);
  sign("found @%x, up @%x",pn,pw);
  
  if (!pn) {
    sign("no such node :(");
    return xleave(avlNode*,NULL);
  }

  if (!pw) pw=&ghostNode;
  
  sign("remove a node\n");
  y=pn;
  
  if (pn->nbrefs) {
    sign("updating references to node...");
    avlcUpdate(tree->cursors,pn);
    sign("done");
  }

  /*   if node has 2 sons, look for the biggest among smallers */
  if (pn->son[0] && pn->son[1]) {
    sign("looking for a swap-node");
    y->bal&=~AVL_DIR;
    y=y->son[0];
    while (y->son[1]) {
      y->bal|=AVL_DIR;
      y=y->son[1]; 
      sign(".");
    }
    sign("found %x\n",y);
    
    balStart=(y->up!=pn)?y->up:y;
    // y = node with only one son 
    
    x=y->son[(y->son[0]==NULL)];     /*x will point to the only son of y */
    sign("unlinking node %x",y);
    y->up->son[(y!=y->up->son[0])]=x;/*parent pointer to myself is now     */
    if (x) x->up=y->up;              /*  a pointer to my only son */
    
    sign("replacing %x by %x\n",pn,y);
    memcpy(y,pn,sizeof(avlNode));     // replaces PN by Y
    sign("avlNode structure copied\n");
    sign("pw=%x, {pw->son[0]!=pn}=%x\n",pw,(pw)?(pw->son[0]!=pn):-1);
    pw->son[(pw->son[0]!=pn)]=y;      // ... for  pw ...
    sign("sons for pn: (%x, %x)",pn->son[0],pn->son[1]);
    if (pn->son[0]) pn->son[0]->up=y; // ... for left son 
    if (pn->son[1]) pn->son[1]->up=y; // ... and for right son
    sign("replacement done\n");
  }
  else {
    balStart=pw;
    x=y->son[(y->son[0]==NULL)];    /* x now points to Y's only son */
    sign("unlinking node %x\n",y);
    sign("sons for pn: (%x, %x)",pn->son[0],pn->son[1]);
    y->up->son[(y!=y->up->son[0])]=x;/* my parent's pointer to me is now   */
    if (x) x->up=y->up;              /*  a pointer to my only son */
  }  
  
  // PN can now be deleted
  
  // balance (from, add/del)
  _avlBalance(balStart,&ghostNode,0);
  tree->root=ghostNode.son[0];
  /* if by any chance the tree became empty ... */
  if (tree->root) tree->root->up=NULL; /* oops. i had forgot it */
#ifdef __PARANOIA__
  if (!tree->root && ghostNode.son[1]) 
    log(KLOG_PANIC,0,"[AVL]: tree became empty but ghost still has datas@%x!",
	ghostNode.son[1]);
#endif
  tree->nbitems--;
  return xleave(avlNode*,pn);
}
//#!!
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x) //#


//  --------------------------------------------------------
//! Balances the tree again
/*! Balancing is performed upward from the FROM node, clearing
 *  downward informations and updating balances informations
 *
 *  It ends when we reach TO or when a "final operation"
 *  occurs for the current operation mode (defined through ADD)
 *///-------------------------------------------------------
void _avlBalance(avlNode *from,avlNode *to,char add)
{
  avlNode *gf=NULL;
  avlNode *f[2]={NULL,NULL};
 
  int i;
  byte d1,d2;   

  enter(DBMISC|DBSTORE,"avl::balance");
  sign("balancing");
  
  while (from!=to) {
    sign("on node %x",from);
	 /* if we added on the left, val<from->data and d1=0
	  * if we added on the right, val>from->data and d1=1
	  * -> d1 = the side where an add has been done.
	  * -> d2 = the side the unbalance occurs.
	  */

    d1=((from->bal & AVL_TORIGHT)==0)^add;
    d2=1 << d1;
    from->bal &=~AVL_DIR; // only leave balance information
    sign("(d1=%i, d2=%i)",d1,d2);

    if (from->bal==AVL_BALANCED) { /* balanced -> heavy */
      sign("balanced.");
      from->bal=d2;
      if (add==0) break; // if we were deleting, then we're done!
    } else 

      if (d2==from->bal) { /* we made it heavy the wrong side :( */
	f[d1]=from->son[d1]; 
	sign("correction:");
	if (((f[d1]->bal & AVL_BALSTATUS) | d2)!=d2) {  /* double rotation */
	  sign("double.");
	  f[d1^1]=from;
	  gf=f[d1]->son[d1^1];
	  sign("future top-node is %x",gf);
	  sign("(manipulating nodes %x and %x)",f[0],f[1]);
	  gf->up=from->up;
	  
	  for (i=0;i<2;i++) {
	    f[i]->up=gf;
	    if (gf->son[i]) gf->son[i]->up=f[i];
	    f[i]->son[i^1]=gf->son[i];
	    gf->son[i]=f[i];
	    f[i]->bal=(f[i]->bal & AVL_DIR) | AVL_BALANCED;
	  }
	  
	  if ((gf->bal & AVL_BALSTATUS)!=AVL_BALANCED) {
	    f[gf->bal & 1]->bal=(gf->bal & AVL_BALSTATUS) ^ AVL_BALSTATUS;
	    gf->bal=AVL_BALANCED;
	  }
	} else {    /* simple rotation */
	  sign("simple.");
	  gf=f[d1]; gf->bal&=AVL_BALSTATUS;
	  from->bal=from->bal-gf->bal;
	  if (gf->bal==AVL_BALANCED) 
	    gf->bal=d2^3; 
	  else gf->bal=AVL_BALANCED;
	  
	  gf->up=from->up;
	  from->up=gf;
	  if (gf->son[d1^1]) 
	    gf->son[d1^1]->up=from;
	  from->son[d1]=gf->son[d1^1];
	  gf->son[d1^1]=from;

	}  /* rotations done */
      
	from=gf; 
      
	from->up->son[(from->up->bal & AVL_DIR)>0]=from;
	sign("going on = %b",(gf->bal==AVL_BALANCED)==add,"no","yes");

	if (((gf->bal & AVL_BALSTATUS)==AVL_BALANCED)==add) break;
      } 

      else { /* made heavy the lightweight side -> balanced again */
	sign("re-balanced.");
	from->bal=AVL_BALANCED;
	if (add==1) break;
      }
    sign("\n");
    from=from->up;
  }
  leave ();
}



//! build a cursor for sequential walk
avlCursor* avlMap(avlTree *me)
{
  enter(DBMEM,"avl::map");
  return xleave(avlCursor*,avlcNew(me));
  
}



