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
 *******************************************************************/
#ifndef __CELLMAN_H
#define __CELLMAN_H

#include <mem/memobj.h>
#include <sys/kalloc.h>
#include <koLib/krefs.h>
#ifndef __MODULE__
extern moClass cmClass;
#endif
typedef struct cmBlocHead cmBlocHead;
typedef struct cmControl cmControl;

//==================================================================
// OBJET-MEMOIRE
//==================================================================

#define CELL_MAGIC id('C','E','L','L')
//----------------------------------------------------------------
//! Initialisation parameters for a 'CELL' object
/*! The bloc management policy is defined through 'get' and 'give'
 *  functions. if one of those pointers is NULL, the default 
 *  function will be used instead.
 *///-------------------------------------------------------------
typedef struct cmInit {
  kmemProp ctrlp;  //!< required memory properties for controller
  kmemProp blocp;  //!< required memory properties for blocks
  int cellsize;    //!< bytesize of a cell
  int blocsize;    //!< bytesize of a block
  int threshold;   //!< amount of cells below which block list is no more sorted

  cmBlocHead *(*get)(cmControl *me); //!< block request
  void (*give)(cmControl *me,cmBlocHead *bloc); //!< block free (transient)
  void (*kill)(cmControl *me,cmBlocHead *bloc); //!< block free (definitive)
} cmInit;


//! this is the structure hold by class->vtable for CELL class.
typedef struct cmVtable {
  struct cmControl* (*reuse)(moClass *clss, int);
  avlTree reusable;
} cmVtable;

typedef struct cmReference {
  avlNode header;
  dword size; //!< the key
  cmControl* control;
} cmReference;

//-------------------------------------------------------------------------
//! Block management policy
/*! The block management policy is defined by allocation and free functions
 *  for the blocks where we'll get cells. The default policy is to call 
 *  kalloc()/kfree() to manage blocks and use no pool of free blocks (which 
 *  could improve operations performances)
 *///----------------------------------------------------------------------
struct cmBlocPolicy {
  cmBlocHead *(*get)(cmControl *me);            //!< ask for a block
  void (*give)(cmControl *me,cmBlocHead *bloc); //!< release a block
  void (*kill)(cmControl *me,cmBlocHead *bloc); //!< release a block and prevent it to be inserted in the free blocks pool.

  int size;           //!< size of a block (in bytes)
  int cells;         //!< amount of cells available in a block
  cmBlocHead *list; //!< cells-holders blocks list
  cmBlocHead *pool;  //!< blocks pool list.
};


//! structure of a memory object 'CELL' controler
/*! Allocating and freeing cells will require the right controller.
 *  If you try to free a cell with the bad controller (not the one
 *  that allocated it), then the cell will be dropped.
 */
struct cmControl {
  moObject *mo;      //!< related memory object 
  void* (*new)(cmControl *me); //!< allocate a new cell
  void (*free)(cmControl *me,void*); //!< release a cell
  struct cmBlocPolicy bloc; //!< block management policy

  int cellsize;      //!< cell size
  kmemProp prop;     //!< required memory property of blocks
  kRefTable auth;    //!< block authentifier
  int threshold;     //!< non-sorting threshold

};


//======================================================================
// STRUCTURES INTERNES
//======================================================================
//! header for a free cell
/*! note that an used cell has no header. So we have 0% overhead.
 *   \remark: we should enforce the cell size is a multiple of sizeof(cmCell)
 */
typedef struct cmCell {
  struct cmCell *next;
} cmCell;

//! header for a cell-provider block.
/*! the new() method of cmControl peeks the memory out of pre-splitted
 *  chunks of memory called blocks. this structure defines what information
 *  has to be retained about those blocks.
 */
struct cmBlocHead {
  dword id;        //!< block identifier
  /*!< this will help us to confirm a computed block address do belong
   *   to this cell provider.
   */
  cmBlocHead *prev, *next; //!< chaining to other blocks.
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

moObject *cellManNew(moClass *_class,cmInit *p);
kStatus cellManKill(moClass *_class,moObject *me);
kStatus cellManFind(moClass *_class,void *addr,moObject **res);
kStatus cellManHnd(moClass *_class,moObject *it,moMessage msg);

#ifndef __MODULE_HELPER__
static inline cmControl *cmReuseBySize(int size)
{
  moClass *_class=moFindClass(CELL_MAGIC);
  if (_class) return ((cmVtable*)_class->vtable)->reuse(_class,size);
  else return NULL;
}
#endif
#endif
