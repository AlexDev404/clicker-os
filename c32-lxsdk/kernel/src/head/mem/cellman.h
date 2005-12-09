/*******************************************************************
 ** Name:	Cell Manager.					  **
 ** Class:	Memory Object				          **
 ** User:	Anyone who needs it?				  **
 ** UserLevel:	Kernell? or system programs (DPL1)		  **
 **===============================================================**
 ** Goal: provides a fast method to manage a collection of fixed  **
 **       size "cells" of memory.                                 **
 **---------------------------------------------------------------**
 ** Initial release: Pype - 13.10.00                              **
 ** Last Change: Pype - 10.05.04 - dropping obsolete code         **
 *******************************************************************/
#ifndef __CELLMAN_H
#define __CELLMAN_H

#include <mem/moclass.h>
#include <koLib/setavl.h>
#include <sys/kalloc.h>
#include <koLib/krefs.h>


extern struct cmClass cmCoreClass;
typedef struct cmBlockHead cmBlockHead;
typedef struct cmObject cmObject;

//==================================================================
// OBJET-MEMOIRE
//==================================================================
#define CELL_MAGIC "cell"

//----------------------------------------------------------------
//! Initialisation parameters for a 'CELL' object
/*! The block management policy is defined through 'get' and 'give'
 *  functions. if one of those pointers is NULL, the default 
 *  function will be used instead.
 *///-------------------------------------------------------------
typedef struct cmInit {
  kmemProp ctrlp;  //!< required memory properties for controller
  kmemProp blockp;  //!< required memory properties for blockks
  int cellsize;    //!< bytesize of a cell
  int blocksize;    //!< bytesize of a block
  int threshold;   //!< amount of cells below which block list is no more sorted

  cmBlockHead *(*get)(cmObject *me); //!< block request
  void (*give)(cmObject *me,cmBlockHead *block); //!< block free (transient)
  void (*kill)(cmObject *me,cmBlockHead *block); //!< block free (definitive)
} cmInit;

//! NEW
typedef struct cmClass {
  moClass _;
#ifdef __VIRTUAL_METHODS__
  struct cmObject* (*reuse)(cmClass *clss, int);
  void* (*new)(cmObject *me); //!< allocate a new cell
  void (*free)(cmObject *me,void*); //!< release a cell
#endif
  avlTree reusable;
} cmClass;  


typedef struct cmReference {
  avlNode header;
  dword size; //!< the key
  cmObject* control;
} cmReference;

//-------------------------------------------------------------------------
//! Block management policy
/*! The block management policy is defined by allocation and free functions
 *  for the blocks where we'll get cells. The default policy is to call 
 *  kalloc()/kfree() to manage blocks and use no pool of free blocks (which 
 *  could improve operations performances)
 *///----------------------------------------------------------------------
struct cmBlockPolicy {
  cmBlockHead *(*get)(cmObject *me);            //!< ask for a block
  void (*give)(cmObject *me,cmBlockHead *bloc); //!< release a block
  void (*kill)(cmObject *me,cmBlockHead *block); //!< release a block and prevent it to be inserted in the free blocks pool.

  int size;           //!< size of a block (in bytes)
  int cells;         //!< amount of cells available in a block
  cmBlockHead *list; //!< cells-holders blocks list
  cmBlockHead *pool;  //!< blocks pool list.
};


//! a single cell provider...
struct cmObject {
  struct cmClass *_class;
  struct cmBlockPolicy block; //!< block management policy

  int cellsize;      //!< cell size
  kmemProp prop;     //!< required memory property of blocks
  kRefTable auth;    //!< block authentifier
  int threshold;     //!< non-sorting threshold
};

#ifdef __VIRTUAL_METHODS__
#define cmNew(me) ((me)->_class->new((me)))
#define cmFree(me,it) ((me)->_class->free((me),(it)))
#define cmReuse(cl,size) (cl->reuse(_cl,size))
#else
void* cmNew(struct cmObject *me);
void cmFree(struct cmObject *me, void *cell);
cmObject *cmReuse(struct cmClass *cl, int size);
#endif


//======================================================================
// INTERNAL STRUCTURES
//======================================================================
//! header for a free cell
/*! note that an used cell has no header. So we have 0% overhead.
 *   \remark: we should enforce the cell size is a multiple of sizeof(cmCell)
 */
typedef struct cmCell {
  struct cmCell *next;
} cmCell;

//! header for a cell-provider block.
/*! the new() method of cmObject peeks the memory out of pre-splitted
 *  chunks of memory called blocks. this structure defines what information
 *  has to be retained about those blocks.
 */
struct cmBlockHead {
  dword id;        //!< block identifier
  /*!< this will help us to confirm a computed block address do belong
   *   to this cell provider.
   */
  cmBlockHead *prev, *next; //!< chaining to other blocks.
  /*!< everytime one block has been completely used, we allocate a 
   *   new one and chain them in a double-linked list.
   */
  cmCell *cells; //!< list of the free cells available in this block.
  int nbcell; //!< how much free cells remains ?
  kid32 magic;   //!< old identifier (blocman-like)
  char data[0]; //!< the cells themselves.
};


//==================================================================
// DECLARATIONS
//==================================================================

cmObject *cmCreate(cmClass *_class,cmInit *p);
kStatus cmDestroy(cmClass *_class,cmObject *me);
kStatus cmHandler(cmClass *_class, cmObject *it, moMessage msg);


//==================================================================
// utility function to WriteYourOwnBlockPolicy
//==================================================================
void cmPrepareBlock(cmObject *me,cmBlockHead *b);
void cmUnlinkBlock(cmObject *me,cmBlockHead *b);


#ifndef __MODULE_HELPER__
static inline cmObject *cmReuseBySize(int size)
{
  cmClass *_class=(cmClass*)moFindClass(CELL_MAGIC);
  if (_class) return cmReuse(_class,size);
  //((cmVtable*)_class->vtable)->reuse(_class,size);
  else return NULL;
}
#endif
#endif
