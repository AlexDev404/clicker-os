
avlTree* (*avlCtor)(int isize, int ksize, int (*cmp)(void *k1, void *k2));
void (*avlDtor)(avlTree *me);
kStatus (*avlAdd)(avlTree *me,void *item,void *key);
avlNode* (*avlDel)(avlTree *me,void *key);
void* (*avlFind)(avlTree *me,void *key);
avlcursor_object* (*avlMap)(avlTree *me);

typedef avlNode* (adel)(avlTree *me, void *key);
typedef avlcursor_object* (amap)(avlTree *me);

kStatus _init()
{
  if (setAvlClass) {
	avlCtor=setAvlClass->ctor;
	avlDtor=setAvlClass->dtor;
	avlAdd=setAvlClass->add;
	avlDel=(adel*)setAvlClass->del;
	avlFind=setAvlClass->find;
	avlMap=(amap*)setAvlClass->map;
	log(KLOG_LOG,0,"avl class copied : class=%x, ctor=%x, dtor=%x",
		setAvlClass,setAvlClass->ctor,setAvlClass->dtor);
  }
  return (setAvlClass!=NULL);
}
