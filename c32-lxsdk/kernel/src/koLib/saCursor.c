/**************************************************************
 ** Iterators implementation for AVL sets                    **
 **----------------------------------------------------------**
 ** cursors ( or iterators or mappers) allow sequential brow-**
 ** -sing of a direct-access set.                            **
 **----------------------------------------------------------**
 ** Initial Release : pype -- 20.10.00                       **
 ** Last Change : pype -- 24.10.00 : support for cursors     **
 **************************************************************/

//#define __NO_DEBUG__
#include <sys/global.h>
#include <mem/cellman.h>
#include <koLib/setavl.h>
#include <koLib/cursor.h>
#include <sys/error.h>

//! class parameters for AVL cursors (iterators)
avlNode *avlcMove(avlCursor *me,setMove to);
void avlcDtor(avlCursor *me);
avlCursor* avlcCtor(avlTree *it);

setcursor_class setcAvlClass={
	ctor:(setcursor_ctor*)avlcCtor,
	dtor:avlcDtor,
	move:(setcursor_move*)avlcMove,
};
cmControl *cursorCellProvider;

//! build a new cursor
/*! initially, the cursor is set invalid, which means
 *  you'll have to give it a position before starting
 *  to advance in the set.
 */
avlCursor* avlcCtor(avlTree *it)
{
  avlCursor *me;
  cmControl *cl=cursorCellProvider;
  enter(DBSTORE,"avlcursor::avlcursor");
  sign("allocating...\n");
  me=(avlCursor*)(cl->new(cl));
  if (me) {
    sign("initialising...\n");
    me->_class=&setcAvlClass;
    me->set=(set_object*)it;
    me->prev=NULL;
    me->stat=SETCS_INVALID;
    me->curr=NULL;

    sign("linking...");
    me->next=it->cursors;
    sign("%x | %x | %x",me->prev,me,me->next);
    anykey();
    it->cursors=me;
  }
  leave();
  return me;
}
// macro for node references count.
#define ref(n) if(n) ((avlNode*)n)->nbrefs++
#define unref(n) if (n) ((avlNode*)n)->nbrefs--


//! destroys a cursor.
void avlcDtor(avlCursor *me)
{
  enter(DBSTORE,"avlCursor::~avlCursor");
  if (me) {
    sign("decrementing link count for %x",me->curr);
    unref(me->curr);

    sign("unlinking %x|%x|%x\n",me->prev,me,me->next);
    anykey();
    if (me->prev) me->prev->next=me->next;
    else me->set->cursors=me->next;
    if (me->next) me->next->prev=me->prev;

    sign("freeing\n");
    cursorCellProvider->free(cursorCellProvider,me);
  }
  leave();
}


//=============================================================
//! moves the cursor to another item
//-------------------------------------------------------------
/*! This version of AVL trees only support CURR,NEXT and BOF
 *  If NULL is returned, the node status can help defining 
 *  the error cause:
 *   - SETCS_INVALID: no node found for the request
 *   - SETCS_ATEOF:   no next node (end of set reached)
 *///==========================================================
avlNode *avlcMove(avlCursor *me,setMove to)
{
  avlNode *it=NULL;
  avlTree *tr=(avlTree *)me->set;
  enter(DBSTORE,"avlCursor::move");
  if (me) {
    switch(to) {
    case SET_SEEKCURR:
      sign("setting to current (@%x)",tr->lastSeek);
      it=tr->lastSeek;
      me->stat=(it)?SETCS_NORMAL:SETCS_INVALID;
      break;
    case SET_SEEKBOF:
      sign("setting to BOF");
      for (it=tr->root;it && it->son[0];it=it->son[0]) sign(".");
      me->stat=SETCS_NORMAL;
      break;
      /*    case SET_SEEKEOF:
	    sign("setting to EOF");
	    for (it=tr->root;it && it->son[1];it=it->son[1]) sign(".");
	    me->stat=SETCS_ATEOF;
	    break;*/
    case SET_SEEKNEXT:
      /* Look for the next node. If the current node has a right son,
	 next is the smallest of the right sons, otherwise, it's the
	 first parent node which key is bigger.
      */
      if (me->stat == SETCS_ATBOF) it=avlcMove(me,SET_SEEKBOF);
      if (me->stat & SETCS_ATEOF) it=NULL;
      else {
	sign("going one forward...\n");
	it=me->curr;
	if (it->son[1]) {
	  sign("moving down to next");
	  for (it=it->son[1];it && it->son[0];it=it->son[0]) sign(".");
	  sign("ok\n");
	}
	else {
	  sign("up");
	  sign("curr=%x, up=%x, cmp=%x",it->data[0],it->up->data[0],
		tr->compare(it->data,it->up->data));
	  for(it=me->curr; it->up &&
		(tr->compare(it->data,it->up->data)>=0);
	      it=it->up) sign(".");
	  it=it->up;
	  sign("ok\n");
	}
      }
      break;
    default:
      it=NULL;
      break;
    }
    if (it) {
      sign("changing references...\n");
      unref((avlNode*)me->curr);
      ref((avlNode*)it);
      me->curr=it;
    }
  }
  leave();
  return it;
}


//============================================================
//! updates a list of cursor
//------------------------------------------------------------
/*  - we will compute the predecessor only once and avoid 
 *    the computation if possible
 *///---------------------------------------------------------
void avlcUpdate(avlCursor *list, avlNode *node)
{
  avlNode *prev=NULL;
  int pok=FAIL;
  avlTree *tree=(avlTree*)((list)?list->set:NULL);
  enter(DBSTORE,"avlCursor::update");
  
  if (!node) {leave(); return;}

  while (list) {
    if (list->curr==node) {
      if(!pok) {
	sign("calculating previous node from %x:",node);
	if (node->son[0]) {
	  sign("going down");
	  for(prev=node->son[0];prev->son[1];prev=prev->son[1])
	    sign(".");
	  sign("done (%x)\n",prev);
	}
	else {
	  sign("going up");
	  for(prev=node->up;prev && tree->compare(prev->data,node->data)>0;
	      prev=prev->up)
	    sign(".");
	  sign("done (%x)\n",prev);
	}
      }
      list->curr=prev;
      if(!prev) list->stat=SETCS_ATBOF;
    }
    list=list->next;
    sign("(%x)",list);
    anykey();
  }
  leave();
}



//------------------------------------------------------------------
//! AVL (cursors) component initialisation
/*! guarantees we have a CELL manager to build cursors objects
 *///---------------------------------------------------------------
/**** modinit_h ****/
kStatus avlcInit() 
{
  moObject *mo;
  //! initialisation parameters for the cell provider.
  cmInit init={KMEM_USER,KMEM_USER,sizeof(avlCursor),4096,
	       4,NULL,NULL,NULL};
  enter(DBSTORE,"avl::INIT");
  mo=cmClass.new(&cmClass,&init);
  if (!mo) errlog(KLOG_SEVERE,0,"cannot create a map provider for AVLs");
  cursorCellProvider=mo->controller;
  sign("map provider @%x",cursorCellProvider);
  leave();
  return (int)cursorCellProvider;
}

#ifdef __TEST_COMPONENTS__
int intCompare(void *k1, void* k2)
{
  return (*(int*)k1)-(*(int*)k2);
}


typedef struct item {
  avlNode head;
  int k;
} item;

#include <sys/display.h>
#include <sys/sos.h>
#endif

/**** modinit_h ****/
kStatus avlcTest()
{
#define TESTSIZE 16
  item test[TESTSIZE];

#ifdef __TEST_COMPONENTS__
  avlTree *tree;
  avlCursor *c;
  item *p;
  int i;

  enter(DBSTORE|DBMISC,"avlcTest");

  memset(test,0,TESTSIZE*sizeof(item));

  anykey();
  anykey();
  tree=avlCtor(sizeof(avlNode)+sizeof(int),sizeof(int),intCompare);

  if (!tree) {kprint(KERROR "cannot create a new tree :(\n"); SOS_exit();}
  sign("avl set built @%x\n",tree);
  anykey();
  sign("add test");
  for (i=0;i<TESTSIZE;i++) {
    test[i].k=i;
    if (!avlAdd(tree,&(test[i]),NULL)) {
      kprint(KERROR "unexpected error while adding");
      SOS_exit();
    }
    sign(".");
    anykey();
  }
  sign("done\n");
  anykey();
  sign("map test");
  i=0;
  if (!(c=avlMap(tree))) {
    kprint(KERROR "cannot create a cursor for that tree");
    SOS_exit();
  }
  anykey();
  for(p=(item*)avlcMove(c,SET_SEEKBOF);p;p=(item*)avlcMove(c,SET_SEEKNEXT)) {
    sign("(got %x = %i)",p,p->k);
    if (p->k!=i) {
      kprint(KERROR "bad sequence number (expected %i)",i);
      SOS_exit();
    }
    i++;
    anykey();
  }
  if (i!=TESTSIZE) {
    kprint(KERROR "not enough items presents (only %i)",i);
    SOS_exit();
  }
  anykey();
  sign("done\n");
  sign("deleting cursor\n");
  anykey();

  avlcDtor(c);
  sign("delete test");
  anykey();

  for (i=0;i<TESTSIZE;i++) {
    sign("(%i)",i);
    if ((item*)avlDel(tree,&i)!=test+i) {
      kprint(KERROR "bad return for avlDel()");
      SOS_exit();
    }
    sign(".");
    anykey();

  }
  sign("done\n");
  anykey();

  sign("deleting tree\n");
  avlDtor(tree);
  anykey();

  leave();
#undef TESTSIZE
#endif
};

/**** modinit ****
      {"avlCursor",INIT_STAGE2|INIT_MISC,avlcInit,avlcTest},
*****************/
