/************************************************************************
 ** balanced trees (BTREES) implementation                             **
 **--------------------------------------------------------------------**
 ** to BTREE or not to be ?                                            **
 ** WARNING: this file makes wild use of some GCC extensions like      **
 **    lexical scoping of functions, etc. Do not change a bit before   **
 **    you really know what you are doing: KDS really *RELIES* on it   **
 **--------------------------------------------------------------------**
 ** Initial Release : WFS - Btree (1999) by Kris & Pype                **
 ** Last Change: pype - 01.11.00 - Clicker way doing things            **
 **              pype - 06.11.00 - any-sized key, no more FLAGS        **
 **              pype - 17.11.00 - dtor & xset extension               **
 **              pype - 20.10.01 - specific node allocator support     **
 ** Last Debug:  pype - 10.11.00 - first test of btAdd                 **
 **              pype - 11.11.00 - changing semantic for "parent" field**
 **              pype - 24.11.00 - added btUpdate                      **
 **              pype - 10.02.01 - btDtor corrected                    **
 ** pype - 13.11.01 - inserting @[1] in a full node made the PeekLeft  **
 **         function inserting @[N] in left node, which is invalid and **
 **         made the record to be lost. PeekRight should be checked for**
 **         the same bug ...                                           **
 **      A "SEVERE" error is now logged by recIns if it happens.       **
 ** pype - 25.05.02 - peekright was using %nfo->size instead of %nfo->max
 **  	    recCheck feature added for control of key ordering (only   **
 **         in __PARANOIA__ mode).                                     **
 ************************************************************************/

#include <sys/global.h>
#include <koLib/setBtree.h>
#include <koLib/cursor.h>
#include <sys/kalloc.h>
#include <sys/error.h>
#include <slang.h>

#define BTREE_NODE_SIZE 4
#define BTREE_LEAF_SIZE 6

//#define __PARANOIA__

bTree *btXCtor(int isize, int ksize, int (*cmp)(void* k1, void* k2),
	       /*struct btXinit*/ void *x);
bTree *btCtor(int isize, int ksize, int (*cmp)(void* k1, void* k2));
void btDtor(bTree *tree);
kStatus btFind(bTree *tree,void *key, void* target);
kStatus btAdd(bTree *tree, void *rec);
kStatus btDel(bTree *tree, void *key);
struct btreecursor_object* btMap(bTree* tree);
kStatus btUpdate(bTree* tree, void *item);

//--------------------------------------------------------------------
//! "kolib.sets.btree" class descriptor
/*! as the SETS class is not designed to manipulate FLAGS, btSetAdd,
 *  btSetDel and btSetFind will ignore them. This means btAdd adds
 *  a record with null flags, and btFind won't return them
 *///-----------------------------------------------------------------
btree_class setBtreeClass=xset_init(0,btCtor,btDtor,
				    SET_COPY|SET_SORTED,
				    btAdd,
				    btDel,
				    btFind,
				    btMap,
				    btXCtor,
				    btUpdate);

#include "BtreeRec.c"


bTree *lasttree=NULL;


/**************************************************************************
 **   CONSTRUCTORS - DESCTRUCTORS                                        **
 **************************************************************************/

void btNodeDtor(setBtNode *node)
{
  enter(DBSTORE|DBMISC,"btree::~node");
  kfree(node);
  leave();
}

//===================================================================
//! allocates a node that match _nfo_
/*! We will try to use the specific allocator from NFOs.
 *  if nothing specified, then we simply use a kalloc(KMEM_USER)
 *///================================================================
setBtNode *btNodeCtor(setNodeFlags f,setBtInfos *nfo)
{
  setBtNode *me=NULL;
  int sz;
  enter(DBSTORE|DBMISC,"btree::mknode");
  
  sz=sizeof(setBtNode)+nfo->max*nfo->size;
  if (f&BT_HASFLAGS) sz+=nfo->max;
  sign("allocating %x bytes for the node",sz);
  if (nfo->newnode) me=(setBtNode*)nfo->newnode(sz);
  else me=(setBtNode*)kalloc(KMEM_USER,sz);
  sign("%b\n",me,"ok","fail");

  if (me) {
    sign("initializing header... ");
    me->parent=NULL; me->sib[0]=NULL; me->sib[1]=NULL;
    me->flags=f;
    me->items=0;
  }
  return xleave(setBtNode *,me);
}

//======================================================================
//! "extended" version of constructor.
/*! allows finer parameters (records per leaf node, links per index node
 *  ) and reusing these parameters in many sets that have sames.
 *///===================================================================
bTree *btXCtor(int isize, int ksize, int (*cmp)(void* k1, void* k2), void* xi)
{
#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) xleave(bTree *,x)
  bTree *me=NULL;
  struct btXinit *x=(struct btXinit*)xi;
  
  enter(DBSTORE,"btree::btree");
  sign("allocating... ");
  if (x->newtree) me=(bTree*)x->newtree(sizeof(bTree));
  else me=kalloc(KMEM_USER,sizeof(bTree));
  if (me) {
    sign("initializing... ");
    me->_class=(btree_class*)&setBtreeClass;
#ifdef __SHARED_SETS__
    { kmutex m={0,0,0}; me->mutex=m; }
#endif
    me->itemsize=isize; me->keysize=ksize;
    me->cursors=NULL;
    me->nodenfo=x->nodenfo;
    me->leafnfo=x->leafnfo;

    sign("making initial leaf\n");
    me->root=btNodeCtor(BT_LEAF,me->leafnfo);
    if (!me->root)
      errsign(KERR_NOMEM,"not enough memory to build first node");
    me->levels=1;
    sign("ok.\n");
  }
  return xleave(bTree*,me);
}

//================================================================
//! Builds a "BTREE" Construit un ensemble de type "Btree"
/*! In addition to the set descriptor, we add an initial empty leaf
 *  node. We also build two information descriptors from the set
 *  descriptor
 *///=============================================================
bTree *btCtor(int isize, int ksize, int (*cmp)(void* k1, void* k2))
{
  bTree *me=NULL;

  enter(DBSTORE,"btree::btree");
  sign("allocating... ");
  me=kalloc(KMEM_USER,sizeof(bTree)+2*sizeof(setBtInfos));
  me->nodenfo=(setBtInfos*)(me+1);
  me->leafnfo=me->nodenfo+1;
  if (me) {
    sign("initializing... ");
    me->_class=(btree_class*)&setBtreeClass;
#ifdef __SHARED_SETS__
    { kmutex m={0,0,0}; me->mutex=m; }
#endif
    me->itemsize=isize; me->keysize=ksize;
    me->cursors=NULL;
    {
      setBtInfos n={BTREE_NODE_SIZE,ksize+sizeof(void*),0,cmp};
      setBtInfos l={BTREE_LEAF_SIZE,isize,0,cmp};
      *me->nodenfo=n;
      *me->leafnfo=l;
    }
    sign("making initial leaf\n");

    me->root=btNodeCtor(BT_LEAF,me->leafnfo);
    if (!me->root)
      errsign(KERR_NOMEM,"not enough memory to build first node");
    me->levels=1;
    sign("ok.\n");
  }
  return xleave(bTree*,me);
}
#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)
//========================================================================
//! Destroyer
/*! According to the xset convention, destroying the tree MUST destroy
 *  all of its internal nodes.
 *  Note: nothing force us to free components referred by the nodes !
 *///=====================================================================
void btDtor(bTree *tree)
{
  setBtNode *n=tree->root;
  setBtNode *prev=NULL;
  setBtNode *d=NULL;

  enter(DBSTORE,"btree::~btree");
  
  sign("searching down");
  while (n->flags & BT_LEAF == BT_NODE) {
    n->parent=prev;
    prev=n;
    n=(setBtNode*)(n->data+tree->keysize);
    sign(".");
  }
  
  while(n) {
    sign("deleting level from %x");
    for(d=n; d; d=n){
      n=n->sib[1];
      btNodeDtor(d);
    }
    sign("level up\n");
    n=prev;
    if (prev) prev=prev->parent;
  }

  kfree(tree);
  leave();
}

/************************************************************************
 ***  SET OPERATIONS                                                  ***
 ************************************************************************/

//! messages sent to an upper block when adding a node
enum setAddMessage {
  MSG_NOPE,   //!< no message
  MSG_INSERT, //!< insert request
  MSG_KEY,    //!< tells a new smallest key is there (an update request)
  MSG_DELETE=MSG_INSERT,
  MSG_KEY2=4
};

//! target for swapping records with one of sibling nodes
enum setTarget {  
  TGT_NONE,  //!< no sibling can swap records -> split needed
  TGT_LEFT,  //!< swap with leftmost sibling
  TGT_RIGHT, //!< swap with rightmost sibling
  TGT_THIS,  //!< no swap is needed: we can add it in this block
  TGT_MERGE  //!< not a swap: we need a MERGE !
};

//----------------------------------------------------------------
//! returns the number of records to be moved from N1 to N2
/*! After this transfer, N1 and N2 will have - with a tolerance of
 *  one record - the same number of records.
 *  The goal is to free space in N1, so if the difference is 
 *  1 unit, we will still transfer 1 item to N2
 *///-------------------------------------------------------------
  
static int computeTransferSize(setBtNode *n1, setBtNode *n2) 
{
  int t=(n1->items - n2->items)/2;
  return (t)?t:1;
}

//================================================================
//! Look for a record in a BTREE
/*! We use a "cursor" to give infos with the caller. We get the
 *  tree and we return the position
 *  This function is INTERNAL and shouldn't be call from outer worl
 *///-------------------------------------------------------------
// ChangeLog: 11.11.00: Computes the "path" when going down
//----------------------------------------------------------------
/*! The "cursor" is followed by an array of ints which will hold
 *  the "path" taken (which pointer has been followed in each node)
 *  This array MUST have enough entries (at least the amount of levels)
 *///=============================================================
kStatus btSearch(btCursor *cr, void *key)
{
  bTree *t=cr->tree;
  setBtNode *curr=t->root,*prev=NULL;
  kStatus found;

  enter(DBSTORE,"btree::search");
  lasttree=t;
  sign("moving down to leaf node");
  cr->level=0;
  while (curr && curr->flags==BT_NODE) {
    sign(".");
    if (!recFind(curr,t->nodenfo,key,&(cr->path[cr->level]),1))
      cr->path[cr->level]--;
    sign("(entry is %ac @ %i in %x)",
	 t->nodenfo->size,curr->data + t->nodenfo->size*cr->path[cr->level],
	 cr->path[cr->level],curr);
    curr->parent=prev;
    prev=curr;
    curr=*(setBtNode**)((curr->data + t->nodenfo->size*cr->path[cr->level])+
		      t->keysize);
    cr->level++;
    sign("@ level %i, current block is %x",cr->level, curr);
  }
  sign("done\n");
  anykey();
  if (curr) {
    curr->parent=prev;
    sign("searching in leaf node.\n");
    found=recFind(curr,t->leafnfo,key,&(cr->path[cr->level]),0);
  } else found=FAIL;
  cr->node=curr;
  sign("search %b\n",found,"sucessful","failed");
  return intleave(found);
}

//======================================================================
//! Updates a record.
//======================================================================
kStatus btUpdate(bTree *tree, void *item)
{
  byte datas[(sizeof(int)*tree->levels)+sizeof(btCursor)];
  btCursor *c=(btCursor*)datas;
  int *path=(int*)(datas+sizeof(btCursor));
  kStatus found;

  enter(DBSTORE,"btree::update");
  c->tree=tree;
  found=btSearch(c,item);
  if(found) {
    sign("copying...");
    memcpy(c->node->data+c->path[c->level]*tree->leafnfo->size,
	   item, tree->leafnfo->size);
  }
  leave();
  return found;
}


//=======================================================================
//! retreives an item with _key_ and copies it into _target_
//=======================================================================
kStatus btFind(bTree *tree,void *key, void* target)
{
  byte datas[(sizeof(int)*tree->levels)+sizeof(btCursor)];
  btCursor *c=(btCursor*)datas;
  int *path=(int*)(datas+sizeof(btCursor));
  kStatus found;

  enter(DBSTORE,"btree::find");
  c->tree=tree;
  sign("searching...\n");
  found=btSearch(c,key);
  if (found) {
    sign("copying record...\n");
    memcpy(target,c->node->data+c->path[c->level]*tree->leafnfo->size,
	   tree->leafnfo->size);
  }
  return intleave(found);
}


//==============================================================
//! adds the record _rec_ in _tree_
/*! the key is assumed to be stored at REC's beginning.
 *  We use a stack-allocated zone to store cursor and path
 *///===========================================================
kStatus btAdd(bTree *tree, void *rec)
{
  byte datas[(sizeof(int)*tree->levels)+sizeof(btCursor)];
  btCursor *c=(btCursor*)datas;
  int *path=(int*)(datas+sizeof(btCursor));

  int pos;
  int tsize;              // how much records to be moved
  enum setAddMessage msg; // message to the upper level
  setBtNode *sender=NULL; // message sender
  setBtNode *nextsender=NULL;
  setBtNode *insert;      // block that will receive inserted record
  setBtInfos *nfo;        // infos for this level

  //------------------------------------------------------------
  //! picks a target for record swapping
  // ChangeLog: 11.11.00: "single path" 
  //------------------------------------------------------------
  int selectTarget(setBtNode *node) {
    int t;
    setBtNode *l,*r;
    
    enter(DBSTORE|DBMISC,"btree::add@selectTarget");
    if (node->items < nfo->max) return intleave(TGT_THIS);
    l=node->sib[0]; r=node->sib[1];
    sign("default values: l=%x, r=%x\n",l,r);
    if (c->level>0) {
      sign("checking path: %i into ]0..%i[\n",c->path[c->level-1],
	   c->node->parent->items-1);
      if (c->path[c->level-1]==0) l=NULL;
      if (c->path[c->level-1]==c->node->parent->items-1) r=NULL;
    }
    sign("modified values: l=%x, r=%x\n",l,r);
    if (l && r) {
      t=(l->items < r->items)?TGT_LEFT:TGT_RIGHT;
      if (node->sib[t-1]->items==nfo->max) t=TGT_NONE;
    } else {
      if (l || r) {
	t=(l)?TGT_LEFT:TGT_RIGHT;
	if (node->sib[t-1]->items==nfo->max) t=TGT_NONE;
      } else t=TGT_NONE;
    }
    return intleave(t);
  }
    
  //----------------------------------------------------------------
  //! swap records with leftmost sibling
  /*! will be called if INSERT -> NEXT is modified
   *///-------------------------------------------------------------
  void peekLeft() { 
    setBtNode *b2=c->node->sib[0];

    enter(DBSTORE|DBMISC,"peekLeft()");
    sign("* putting exceeding records to left\n");
    tsize=computeTransferSize(c->node, b2);
    recMove(c->node, 0, b2, b2->items, nfo, tsize);
/* old:: if (pos > tsize) { */
/* produced the "kalloc" disappearing bug */
    if (pos >= tsize) {
      insert=c->node; pos-=tsize;
      sign("* no block change, pos=%i\n",pos);
    } else {
      insert=b2; pos=b2->items - (tsize-pos);
      sign("* insert into %x, pos=%i\n",b2, pos);
    }
    msg=MSG_KEY; nextsender=c->node; 
    leave();
  }
  
  //----------------------------------------------------------------
  //! swap records with rightmost sibling
  /*! Remember selectTarget: we will never put swap records with nodes
   *    that are not under the same parent : sharing keys with bross/
   *    sisters is ok, but not with "cousins" ... hence the absence of
   *    propagation loop for the path update before MSG_KEY is sent.
   *///----------------------------------------------------------------
  void peekRight()  { 
    setBtNode *b2=c->node->sib[1];

    enter(DBSTORE|DBMISC,"peekRight()");
    sign("* putting exceeding records to right\n");
    tsize=computeTransferSize(c->node, b2);
    sign("  %i records will be transfered from %x to %x\n",
	 tsize, c->node, b2);
    if (pos == nfo->max && b2->items+1 == c->node->items) {
      sign("pos=%i, max=%i: direct put-right!\n",pos, nfo->max);
      anykey();
      pos=0; insert=c->node->sib[1]; 
      msg=MSG_KEY;

      /** missing a next sender ?? **/
      nextsender=b2;
      if (c->level) path[c->level-1]++;      
    }
    else {
      recMove(c->node, nfo->max - tsize, b2, 0, nfo, tsize);
      if (pos > nfo->max - tsize) {
	pos-=(nfo->max-tsize); insert=b2;
	sign("* insert into %x, pos=%i\n",b2,pos);
      } else {
	insert=c->node;
	sign("* no change\n");
      }
      msg=MSG_KEY; nextsender=b2; 
      if (c->level) {
	sign("previous position at level %i : %i - node size = %i\n",
		c->level-1, c->path[c->level-1],tree->nodenfo->max);
	c->path[c->level-1]=(c->path[c->level-1]+1)%tree->nodenfo->max;
	sign("position adjusted to %i for level %i\n",
	     c->path[c->level-1],c->level-1);
      }
    }
    leave();
  }
  
  //-----------------------------------------------------------------
  //! splits the block in two blocks
  /*! Updates sibling pointers for the new an neighbourghs blocks
   *///--------------------------------------------------------------
  void doSplit() { 
    setBtNode *b2=btNodeCtor(c->node->flags,nfo);

    b2->sib[0]=c->node;  // moved here for debug purpose.
    enter(DBSTORE|DBMISC,"doSplit()");
    sign("* splitting %x -> (%x %x)\n",c->node,c->node,b2);

    recMove(c->node,nfo->max/2,b2,0,nfo,nfo->max-(nfo->max/2));
    if (pos > nfo->max/2) {
      insert=b2; pos-=(nfo->max/2);
      sign("* inserting into new block, pos=%x\n",pos);
    } else insert=c->node;

    sign("* updating pointers\n");
    b2->parent=c->node->parent; // only a temporary value 
    b2->sib[1]=c->node->sib[1];
    if (b2->sib[1]) b2->sib[1]->sib[0]=b2;
    c->node->sib[1]=b2;
    msg=MSG_INSERT; nextsender=b2; 
    leave();
  } 
  
  //----------------------------------------------------------------
  //! Insert the record in the INSERT block at position POS
  /*! If the c->node is an INDEX node, then we change the "parent" link
   *  of the inserted node so that it matches
   *///-------------------------------------------------------------
  void doInsert() {
    enter(DBSTORE|DBMISC,"doInsert()");
    recIns(insert,nfo,1,pos); // allocate a slot

    if (insert->flags & BT_LEAF) {
      sign("inserting record %x into %x[%i]\n",rec,insert,pos);
      recWrt(insert,nfo,pos,rec,0);
    } else {
      char key[tree->keysize+sizeof(void*)];
      sign("building the new entry (reference to %x)...\n",sender);
      memcpy(key+tree->keysize,&sender,sizeof(void*));
      memcpy(key,sender->data,tree->keysize);
      sign("inserting refernce to %x into %x[%i]\n",sender,insert,pos);
      recWrt(insert,nfo,pos,key,0);
      sender->parent=insert;
    }
    leave();
  }

  //----------------------------------------------------------------
  //! Adds a level in the tree
  /*! The new level will hold the old root (k[0]) and the sender of
   *  MSG_INSERT message
   *  horizontal binding of the two "sub-trees" is performed when
   *  splitting
   *///-------------------------------------------------------------
  void addLevel() {
    setBtNode *newroot;
    setBtNode *oldroot=tree->root;

    enter(DBSTORE|DBMISC,"addLevel()");
    sign("* creating new root node\n");
    newroot=btNodeCtor(BT_NODE,tree->nodenfo);
    nfo=tree->nodenfo;

    sign("* inserting new block\n");
    pos=0; insert=newroot;
    doInsert();
    sign("* inserting old root reference\n");
    sender=oldroot;
    doInsert(); // change the "parent" of sender as being newroot ;)

    /** experimental : try to fix the 'ordering' bug' */
    if (tree->levels==1) {
      sign("fixing minimal key entry");
      if (nfo->minkey)
	memcpy(newroot->data,nfo->minkey,tree->keysize);
      else
	memset(newroot->data,0,tree->keysize);
#ifdef __PARANOIA__
      recCheck(newroot,nfo,"addLevel");
#endif
    }

    tree->root=newroot;
    tree->levels++;
    leave();
  }

  //----------------------------------------------------------------
  //  "Add" body
  //----------------------------------------------------------------
  enter(DBSTORE,"btree::add");
  tree->writeno++;
  c->tree=tree;
  if (btSearch(c,rec)) return intleave(FAIL);

  msg=MSG_INSERT;
  sign("performing insertion:\n");
  while (msg!=MSG_NOPE && c->level>=0) {
    nfo=(c->node->flags & BT_LEAF)?tree->leafnfo:tree->nodenfo;
    sign("level=%i, message %i to be processed\n",c->level,msg);
    anykey();
    switch(msg) {
    case MSG_KEY:
      /*---< modifying the key identifying a block >---------------*/
      pos=path[c->level];
      sign("* updating key for bloc %x into (%x@%i):\n",sender,c->node,pos);
      memcpy(c->node->data+pos*nfo->size,sender->data,tree->keysize);
#ifdef __PARANOIA__
      recCheck(c->node,nfo,"MSG_KEY");
#endif
      if (pos==0)
	sender=c->node;
      else msg=MSG_NOPE;
      break;

    case MSG_INSERT:
      /*---< insertion >-------------------------------------------*/
      /* If we're in a node, we must advance one position to
	 cancel path[]-- effect of btSearch
      */
      pos=(c->node->flags & BT_LEAF)?path[c->level]:path[c->level]+1;
      sign("* inserting into node (%x@%i):\n",c->node,pos);

      switch(selectTarget(c->node)) {
      case TGT_THIS:
	sign("* regular\n");
	insert=c->node;	msg=MSG_NOPE;
	break;
      case TGT_LEFT:
	peekLeft();
	break;
      case TGT_RIGHT:
	peekRight();
	break;
      default:
	doSplit();
	break;
      } /* end of switch (target) */
      doInsert();
      sender=nextsender;
      break;
    } /* end of switch (msg) */
    sign("operation over\n");
    if (msg!=MSG_NOPE)
      c->node=c->node->parent;
    c->level--;
    sign("next step: send message %i from %x to %x\n",msg,sender,c->node);
    sign(".");
  } /* end of while */
  sign("insertion done, checking if necessary to add one level\n");
  if (msg==MSG_INSERT && sender) addLevel();
  return intleave(SUCCESS);
}


//=======================================================================
//! Deletes a record
//=======================================================================
kStatus btDel(bTree *tree, void *key)
{
  byte datas[(sizeof(int)*tree->levels)+sizeof(btCursor)];
  btCursor *c=(btCursor*)datas;
  int *path=(int*)(datas+sizeof(btCursor));

  int pos;
  int tsize;              // amount of records to be swapped
  enum setAddMessage msg,tosend; // message for upper level
  setBtNode *sender=NULL; // message sender
  setBtNode *next=NULL,*nextsender=NULL;
  setBtInfos *nfo;

  //------------------------------------------------------------------
  // updates key c->node[pos] <= sender[0]
  // Re-sends the MSG_KEY signal if the modified key lies at position 0
  //------------------------------------------------------------------
  void updateKey() {
    enter(DBSTORE|DBMISC,"updateKey");
    sign("* updating key for bloc %x into (%x@%i):\n",sender,c->node,pos);
    memcpy(c->node->data+pos*nfo->size,sender->data,tree->keysize);
    if (!tosend && !pos) { tosend=MSG_KEY; nextsender=c->node; }
    leave();
  }

  //---------------------------------------------------------------
  // Define the action to be performed after the deletion is done
  // * If there are more than nfo->max/2 items, nothin' to do.
  // * If they are fewer than max/2, we select a valid neighbourg
  //---------------------------------------------------------------
  enum setTarget selectTarget(setBtNode *node) {
    int t;
    setBtNode *l,*r;

    enter(DBSTORE|DBMISC,"btree::del@selectTarget");
    if (node->items >= nfo->max/2) return intleave(TGT_THIS);
    l=node->sib[0]; r=node->sib[1];

    sign("default values: l=%x, r=%x\n",l,r);
    if (c->level>0) {
      sign("checking path: %i into ]0..%i[\n",c->path[c->level-1],
	   c->node->parent->items-1);
      if (c->path[c->level-1]==0) l=NULL;
      if (c->path[c->level-1]==c->node->parent->items-1) r=NULL;
    } else return intleave(TGT_THIS);

    sign("modified values: l=%x, r=%x\n",l,r);
    if (l && r)
      t=(l->items > r->items)?TGT_LEFT:TGT_RIGHT;
    else if (l || r)
      t=(l)?TGT_LEFT:TGT_RIGHT;
    else return intleave(TGT_NONE);
    sign("selected target is %s\n",(t==TGT_LEFT)?"left":"right");
    
    if (node->sib[t-1]->items-1 < (nfo->max/2)) {
      sign("too few items, have to merge\n");
      t|=TGT_MERGE;
    }
    return intleave(t);
  }

  //------------------------------------------------------------------
  // Steal record to the left block
  void peekLeft() {
    setBtNode *l=c->node->sib[0];
    int tsize=computeTransferSize(l,c->node);
  
    enter(DBSTORE|DBMISC,"peekLeft");
    recMove(l,l->items - tsize,c->node, 0, nfo, tsize);
    msg=MSG_KEY; sender=c->node;
    leave();
  }

  //------------------------------------------------------------------
  // steals records from the right block. If the key[0] were deleted
  // we might have TWO KEY messages !
  void peekRight() {
    setBtNode *r=c->node->sib[1];
    int tsize=computeTransferSize(r,c->node);

    enter(DBSTORE|DBMISC,"peekRight");
    recMove(r, 0, c->node, c->node->items, nfo, tsize);
    if (tosend==MSG_NOPE) { 
      msg=MSG_KEY; sender=r; 
      if (c->level) path[c->level-1]++;
    }
    else { 
      msg=MSG_KEY|MSG_KEY2; sender=c->node;
    }
    leave();
  }

  //-----------------------------------------------------------------
  // merges rmost & lmost into lmost and removes rmost.
  // don't deal with messages
  void merge(setBtNode *lmost, setBtNode *rmost) {
    enter(DBSTORE|DBMISC,"merge");
    sign("* moving records (%x@%i)-%i->(%x@%i)\n",
	 rmost, 0, rmost->items,lmost, lmost->items);
    recMove(rmost, 0, lmost, lmost->items, nfo, rmost->items);
    sign("* updating pointers\n");
    lmost->sib[1]=rmost->sib[1];
    if(rmost->sib[1]) rmost->sib[1]->sib[0]=lmost;
    sign("* killing block %x",rmost);
    btNodeDtor(rmost);
    leave();
  }

  // CAlled when the root only holds one item
  // NOTE: if there is only one level left, we still keep it
  void delLevel() {
    setBtNode *oldroot=tree->root;
    setBtNode *newroot=*(setBtNode**)(oldroot->data + tree->keysize);

    enter(DBSTORE|DBMISC,"delLevel");
    if (tree->levels>1) {
      sign("root was %x and will become %x\n",oldroot, newroot);
      tree->root=newroot;
      newroot->parent=NULL;
      sign("removing bloc %x",oldroot);
      tree->levels--;
      btNodeDtor(oldroot);
      sign("done\n");
    }
    leave();
  }
    
    
  

  //----------------------------------------------------------------------
  // Corps de Del
  //----------------------------------------------------------------------
  enter(DBSTORE,"btree::del");
  tree->writeno++;

  c->tree=tree;
  if (!btSearch(c,key)) return intleave(FAIL);

  msg=MSG_DELETE;
  sign("performing delete:\n");
  while (msg!=MSG_NOPE && c->level>=0) {
    nfo=(c->node->flags & BT_LEAF)?tree->leafnfo:tree->nodenfo;
    pos=path[c->level];
    tosend=MSG_NOPE; nextsender=NULL;
    if (msg & MSG_KEY2) {
      // the [pos] key has changed, but we have another message about [pos+1]
      updateKey();  // put in [pos] the sender's address.
      pos++;
      sender=sender->sib[1];
      msg&=(~MSG_KEY2);
    }
    next=c->node->parent;
    switch(msg) {
    case MSG_KEY:
      updateKey();
      msg=tosend;
      sender=nextsender;
      break;
    case MSG_DELETE:
      // when DELETEing, sender refers to the remaining block ;)
      sign("deleting record %i from bloc %x",pos,c->node);
      recDel(c->node, nfo, 1, pos);
      if (!pos) { tosend=MSG_KEY; nextsender=c->node; }
      switch(selectTarget(c->node)) {
      case TGT_LEFT: peekLeft(); break;
      case TGT_RIGHT:peekRight();break;
      case TGT_LEFT|TGT_MERGE: 
	merge(c->node->sib[0],c->node); 
	msg=MSG_DELETE;
	break;
      case TGT_RIGHT|TGT_MERGE:
	merge(c->node,c->node->sib[1]);
	sign("* emitting message\n");
	if (tosend==MSG_NOPE) {
	  msg=MSG_DELETE;
	  sign("target for upper bloc is now %i\n",path[c->level-1]++);
	  //	  if (c->level) path[c->level-1]++;
	} else {
	  msg=MSG_DELETE|MSG_KEY2;
	  sender=c->node;
	}

	break;
      default:
	if (c->level==0) {
	  if (c->node->items==1) { delLevel(); msg=MSG_NOPE; }
	} else { msg=tosend; sender=nextsender;	}
	break;
      } // end of switch target
      break;
    } // end of switch msg
    if (msg!=MSG_NOPE) c->node=next;
    c->level--;
  } //end of while.
  sign("done\n");
  return intleave(SUCCESS);
}

/***********************************************************************
 *** CURSEURS                                                        ***
 ***********************************************************************/

btreecursor_object *btMap(bTree* tree)
{
  enter(DBSTORE,"btree::map");
  return xleave(btreecursor_object *,btcCtor(tree));
}

#ifdef __DEBUG__
#define INDENT for (i=0;i<depth;i++) sign("  ")

//! Displays recursively the structure of a BTREE on DEBUG console
/*! the "show" function is expected to sign each record (it gets
 *  its pointer only) and then sign a \n.
 *  giving some garbage instead of a function is a pity.
 */
void btShow(bTree *tree, void (*show)(void* record))
{

   void btShowNode(setBtNode *node, int depth)
   {
     int i,j;
     if (node) {
       if (node->flags&BT_LEAF) {
	 INDENT;
	 sign("DATAS node at %x holding %i records:\n",node,node->items);
	 anykey();
	 for (j=0;j<node->items;j++) {
	   INDENT;
	   if (show) show(node->data+j*tree->leafnfo->size);
	   anykey();
	 }
	 sign("\n");
       } else {
	 INDENT;
	 sign("INDEX node at %x holding %i subnodes:\n",node,node->items);
	 anykey();
	 for (j=0;j<node->items;j++) {
	   sign("@%x:",(node->data + tree->nodenfo->size*j));
	   if (show) show(node->data+tree->nodenfo->size*j);
	   sign("\n");
	   btShowNode(*(setBtNode**)((node->data + tree->nodenfo->size*j)+
		      tree->keysize),depth+1);

	 }
       }
     }


   }

   enter(DBSTORE,"showing BTREE");
   if (!tree) tree=lasttree;
   sign("%i levels, %i writes since creation",tree->levels, tree->writeno);
   sign("(show@%x)\n",show);
   btShowNode(tree->root,0);
   sign("--------\n");
   anykey();
   leave();
}

#endif
