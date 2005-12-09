#ifndef __AVLNODE_H
#define __AVLNODE_H

//! structure of an avl node header
struct avlNode{
  struct avlNode *son[2];  //!< pointer to sons (son[0]=leftmost son)
  struct avlNode *up;      //!< parent node pointer (NULL if we're root)
  word nbrefs;      //!< references count (for cursors)
  char bal;         //!< balance
  char flags;       //!< unused in this implementation
  char data[0];            //!< start of datas ...
};

#define AVL_SEARCH_BIGGER 1
#define AVL_SEARCH_SMALLER -1
#define AVL_FOUND 0

#endif
