/*********************************************************************
 ** Abstract sets implementation by balanced trees                  **
 **-----------------------------------------------------------------**
 ** A btSet is made of a collection of LEAVES holding keys and datas**
 ** those leaves are indexed by NODES in a multi-level index.       **
 **-----------------------------------------------------------------**
 ** initial release: pype - about 5.11.00                           **
 ** last debug:                                                     **
 ** last changes: pype-15.11.00 making "nfo" as pointers.           **
 ** pype-20.10.01 - setBtInfos can carry a specific node allocator  **
 *********************************************************************/
#ifndef __SETBTREE_H
#define __SETBTREE_H
#define __VIRTUAL_SETS__
#include <koLib/sets.h>
#include <koLib/bitfield.h>
#include <koLib/cursor.h>


//! general informations about a node
typedef enum setNodeFlags {
  BT_NODE=0,          //!< index node
  BT_LEAF=1,          //!< leaf node (has links to datas)
  BT_HASFLAGS=2       //!< has a FLAG byte for each item
} setNodeFlags;

typedef struct setBtIndexEntry setBtIndexEntry;

//---------------------------------------------------------------------
//! node header structure 
/*! This structure is followed by the nodes entries. These are usually
 *  made of structures with the first dword used as a key.
 *  if BT_HASFLAGS is set, a byte array of flags follows those entries
 *///------------------------------------------------------------------
typedef struct setBtNode{
  struct setBtNode *parent;       //!< pointer to the upper node
  struct setBtNode *sib[2];   //!< pointer to sibling nodes (0=left, 1=right)
  byte flags;                   //!< general informations (setNodeFlags)
  byte items;                   //!< number of busy entries
  byte data[0]; 
} setBtNode;

//! entry structure for an index node
struct setBtIndexEntry {
  void *key;       //!< smallest key of one sub-set
  setBtNode *node; //!< root node for that sub-set
};

//--------------------------------------------------------------
//! constant informations about a tree
/*! this structure is given to itemsets operators to give them
 *  informations missing in setBtNode
 *///-----------------------------------------------------------
typedef struct setBtInfos{
  byte max;        //!< capacity (max entries) of a leaf node
  byte size;       //!< record size (size of a leaf node entry)
  byte keypos;     //!< offset of a key in the set
  int (*cmp)(void* k1,void *k2); //!< key comparator
  /*! XXX: what exactly does it receive ?
   *  should return 'k1-k2' -> positive if k1 > k2, nul if k1==k2 ...
   */

  void* (*newnode)(int size);
  //!< specific node allocator (null = kalloc(USER))
  /*!< the size is given so that you can reuse the same allocator for
   * several type of sets, but it's previsible :
   * sz=sizeof(setBtNode) + nfo->max * nfo->size
   */

  void *minkey;
  /*!< the leftmost key in the tree isn't used by search function in
   *   the index nodes, however, if we want to be able to set up a
   *   invariant function for nodes (i.e. the order is conserved or
   *   the key[i] == node[i].data[0].key), we need to set up a proper
   *   value to that index entry.
   *   If this parameter isn't NULL, the referenced memory is the absolute
   *   lowest key for the cmp() function. If left NULL, the btree will
   *   assume filling the key field with zeroes will give the lowest key.
   */
} setBtInfos;

typedef struct btree_object btree_object;
typedef struct btreecursor_object btreecursor_object;

typedef struct btree_class {
  xset_subclass(btree);
} btree_class;

extern btree_class setBtreeClass;

//! BTREE-type set
struct btree_object {
  xset_inherit(btree);
  setBtNode *root;         //!< root node
  setBtInfos *nodenfo;     //!< informations about index nodes structure
  setBtInfos *leafnfo;     //!< informations about leaf nodes structure
  int levels;              //!< current amount of levels (depth)
  int writeno;             //!< current sequence number for write ops.
};

//! identifies the path to a given item in a set
typedef struct btCursor{
  btree_object *tree;  //!< btree set holding that node
  setBtNode *node;     //!< node holding the item
  int level;
  int path[0];         //!< offset in each node making the path to the item (at least 'level' entries)
} btCursor;

//! setup a tree for a specific use
struct btXinit {
  setBtInfos *nodenfo; //!< defines comparator, allocator and sizes for index nodes
  setBtInfos *leafnfo; //!< defines comparator, allocator and sizes for leaf nodes
  void* (*newtree)(int size); //!< function for allocating a new tree.
};

typedef struct btree_object bTree;
typedef struct setcursor_class btreecursor_class;

//-------------------------------------------------------------------
//! structure of a BTREE iterator 
/*! 
 *///----------------------------------------------------------------
struct btreecursor_object {
  setcursor_inherit(btree); //!< heir from the generic class
  int writeno;              //!< sequence number for write-ops synchro
  byte index;               //!< offset within the leaf
  char copy[0];             //!< local copy of the current item
};

#endif /* SETBTREE_H */

