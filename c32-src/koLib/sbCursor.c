/*******************************************************************
 ** Sequential browsing of BTREE set (cursor / iterators)         **
 **---------------------------------------------------------------**
 ** Concepts: the cursors will hold the reference (block address  **
 **   + offset) AND a copy of the current record (the one below   **
 **   the cursor)                                                 **
 ** - In normal mode, we just advance the reference               **
 ** - If a write operation occured since last read, we use the    **
 **   record copy to find the current record's new position before**
 **   advancing to the new record                                 **
 **---------------------------------------------------------------**
 ** Initial release : Pype - about nov.2001                       **
 ** Last debug :                                                  **
 ** Pype - 4.4.2 : SET_SEEKBOF missing a me->items=0              **
 *******************************************************************/

//#define __NO_DEBUG__

#include <sys/global.h>
#include <koLib/setBtree.h>
#include <koLib/cursor.h>
#include <sys/kalloc.h>

typedef btreecursor_object bCursor;

bCursor *btcCtor(bTree *t);
void btcDtor(bCursor *me);
void* btcMove(bCursor* me, setMove to);

setcursor_class setcBtreeClass=
setcursor_init(0,
	       (setcursor_ctor*)btcCtor, 
	       (setcursor_dtor*)btcDtor, 
	       NULL, 
	       (setcursor_move*)btcMove);



//==================================================================
//! Btree cursors builder
//------------------------------------------------------------------
/*! note that we won't use a CELL manager here provided that the 
 *  size of cursors depends on the record size (we must hold a copy)
 *///===============================================================
bCursor *btcCtor(bTree *t)
{
  bCursor *me;
  
  enter(DBSTORE,"btreecursor::btreecursor");
  me=(bCursor*)kalloc(KMEM_USER,sizeof(btreecursor_object)+t->itemsize);
  if (me) {
    sign("initializing...\n");
    me->_class=&setcBtreeClass;
    me->set=t;
    me->prev=NULL;
    me->stat=SETCS_INVALID;
    me->curr=NULL;
    me->writeno=t->writeno;
    sign("linking...\n");
    me->next=t->cursors;
    t->cursors=me;
  }
  leave();
  return me;
}

//! BTREE cursors destroyer
void btcDtor(bCursor *me)
{
  enter(DBSTORE,"bCursor::~bCursor");
  sign("unlinking...\n");
  if (me->next) me->next->prev=me->prev;
  if (me->prev) me->prev->next=me->next;
  else me->set->cursors=me->next;
  sign("freeing\n");
  kfree(me);
  leave();
}

//============================================================
//! moves a BTREE cursor
//------------------------------------------------------------
/*! WARNING: this routine is recursive: it may call itself
 *  in some case after having returned to a "simpler" case
 *////========================================================
void* btcMove(bCursor* me, setMove to)
{
  void *it;
  bTree *tree=(bTree*) me->set;
  enter(DBSTORE,"btreecursor::move");
  switch(to) {
  case SET_SEEKBOF: {
    setBtNode *n=tree->root;
    sign("setting to BOF");
    while ((n->flags & BT_LEAF) == BT_NODE) {
      n=*(setBtNode**)(n->data+tree->keysize);
      sign(".(%x)",n);
    }
    me->stat=(n->items)?SETCS_NORMAL:SETCS_ATEOF;
    me->curr=n;
    me->index=0;
    it=(n->items)?n->data:NULL;
    sign("source position is %x\n",n->data);
  }
  break;
  case SET_SEEKNEXT:
    switch(me->stat) {
    case SETCS_ATBOF:
      sign("moving from BOF\n");
      it=btcMove(me,SET_SEEKBOF);
      // "cache" copy done by SET_SEEKBOF
      leave();
      return it;
      break;
    case SETCS_ATEOF: 
      sign("EOF reached!\n");
      it=NULL;
      break;
    case SETCS_NORMAL: {
      kStatus found;

      sign("going forward:\n");
      if (me->writeno != tree->writeno) {
	byte datas[(sizeof(int)*tree->levels)+sizeof(btCursor)];
	btCursor *c=(btCursor*)datas;
	int *path=(int*)(datas+sizeof(btCursor));
	
	sign("writes occured since last read.\n");
	me->writeno=tree->writeno;
	
	sign("re-searching for current key\n");
	c->tree=tree;
	found=btSearch(c,me->copy);
	sign("search result:%b found\n",found,""," not");
	me->curr=c->node;
	sign("node=%x, level=%i\n",me->curr, c->level);
	me->index=path[c->level] & 0xff;
      } else found=SUCCESS;
      
      if (found || (!found && me->index == ((setBtNode*)me->curr)->items)) {
	sign("advancing to next record\n");
	if (me->index+1 >= ((setBtNode*)me->curr)->items) {
	  sign("changing node\n");
	  me->curr=((setBtNode*)me->curr)->sib[1];
	  me->index=0;
	  me->stat=(me->curr)?SETCS_NORMAL:SETCS_ATEOF;
	} else me->index++;
      }
      sign("record is @ %i in node %x\n",me->index,me->curr);
      it=(me->stat==SETCS_NORMAL)?
	((setBtNode*)me->curr)->data + tree->itemsize * me->index:NULL;
    } // case SETCS_NORMAL
    break;
    } // switch (me->stat) 
    break;
  default:
    sign("unsupported displacement %i",to);
    it=NULL;
    break;
  } // switch (to)
  sign("copying...\n");
  if (it) {
    memcpy(me->copy,it,tree->itemsize);
    sign(" done\n");
  }
  leave();
  return (it)?me->copy:NULL;
}
