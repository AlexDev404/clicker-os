#ifndef __KOLIB_SET_NOEXPORT
#define __KOLIB_SET_NOEXPORT

#ifdef __COMPONENT__
#define __COMPONENT__ KOLIB_SET
#error "__COMPONENT__ already defined"
#else
#define __COMPONENT__ KOLIB_SET
#endif

typedef struct btreecursor_object bCursor;

#ifndef __SETBTREE_H
typedef struct btree_object bTree;
struct btCursor;
#endif


bCursor *btcNew(bTree *t);
void btcKill(bCursor *me);
void* btcMove(bCursor* me, setMove to);
kStatus btSearch(struct btCursor *cr, void *key);
#ifndef __SETAVL_H
typedef struct setcursor_object avlCursor; 
typedef struct avl_object avlTree;
struct avlNode;
#endif
void avlcUpdate(avlCursor *list, struct avlNode *node);
avlCursor* avlcNew(avlTree *it);






#endif
