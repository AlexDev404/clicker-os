/*!<******************************************************************
 ** Abstract sets implementation by avl trees (binary trees)        **
 **-----------------------------------------------------------------**
 **-----------------------------------------------------------------**
 ** initial release: pype - xx.10.00                                **
 ** last debug:                                                     **
 ** last changes: pype - 18.10.00 : "mapper" added                  **
 **   pype - 22.06.02 - added kernel.api support                    **
 *********************************************************************/

#ifndef __SETAVL_H
#define __SETAVL_H

#include <koLib/sets.h>
#ifndef __MODULE__
extern struct avl_class setAvlClass;
extern struct setcursor_class setcAvlClass;
#else
#ifndef __MODULE_HELPER__
extern struct avl_class *setAvlClass;
extern struct setcursor_class *setcAvlClass;
#endif
#endif

typedef struct avlNode avlNode;
typedef struct avl_object avl_object;
typedef struct setcursor_object avlcursor_object;

//! class structure for an AVL tree
/*! the AVL tree is defined as a set_subclass() of set_class.
 *  the class structure holds information that is shared by 
 *  every instance of this class (mostly the VTBL).
 */
typedef struct avl_class {
  set_subclass(avl);
} avl_class;

//! an AVL set
/* the AVL tree is defined as set_inherit() of set_object.
 * it should only be constructed with avlNew() function.
 */
struct avl_object {
  set_inherit(avl);
  avlNode *root;     //!< root node of the tree
  avlNode *lastSeek; //!< last node accessed by a "find" op.
  int nbitems;
};

//! status of the node
/*! this is the status for an avlNode, telling whether and when it
 *  should be reorganized for a better balancing.
 */
typedef enum setAvlFlags {
  AVL_BALANCED = 0,     //!< balanced node (both sub-trees are equally weighted)
  AVL_HEAVYLEFT = 1,    //!< leftmost sub-tree is "heavy"
  AVL_HEAVYRIGHT = 2,   //!< rightmost sub-tree is "heavy"
  AVL_BALSTATUS = 3,    //!< mask for balance info
  AVL_TOLEFT = 0,       //!< last "seek" operation went to left past this node
  AVL_TORIGHT = 4,      //!< last "seek" operation went to right past this node
  AVL_DIR=4             //!< information about the last seek 
} setAvlFlags;

#include <koLib/avlnode.h>

typedef avl_object avlTree;
typedef avlcursor_object avlCursor;


typedef kStatus(avl_delMethod)(avl_object*,void*);
typedef struct avlcursor_object* (avl_mapMethod)(avl_object*);

#ifndef __KERNEL_API
#ifndef __MODULE__
avlTree* avlNew(int isize, int ksize, int (*cmp)(void *k1, void *k2));
void avlKill(avlTree *me);
kStatus avlAdd(avlTree *me,void *item,void *key);
avlNode* avlDel(avlTree *me,void *key);
void* avlFind(avlTree *me,void *key);
avlcursor_object* avlMap (avlTree *me);
#else
extern avlTree* (*avlNew)(int isize, int ksize, int (*cmp)(void *k1, void *k2));
extern void (*avlKill)(avlTree *me);
extern kStatus (*avlAdd)(avlTree *me,void *item,void *nul);
extern avlNode* (*avlDel)(avlTree *me,void *key);
extern void* (*avlFind)(avlTree *me,void *key);
extern avlcursor_object* (*avlMap)(avlTree *me);
#endif
#else
#define avlNew setAvlClass.new
#define avlKill setAvlClass.kill
#define avlAdd setAvlClass.add
#define avlDel setAvlClass.del
#define avlFind setAvlClass.find
#define avlMap setAvlClass.map
#endif


#define avl_init set_init
#endif
