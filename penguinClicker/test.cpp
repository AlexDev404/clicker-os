// comment
class set {
public:
  set(int isize,int ksize,int (*cmp)(void*,void*));
  int flags;

  virtual int add(void* item,void *key)=0;
  virtual int del(void* item,void *key)=0;
  virtual void* find(void* key)=0;
private:
  int itemsize, keysize;
  int (*compare)(void *key1, void *key2);
};

set::set(int isize, int ksize,int (*cmp)(void *,void*))
{
  itemsize=isize;
  keysize=ksize;
  compare=cmp;
  flags=1;
}

class arraySet:public set {
public:
  arraySet(int ks):set(ks,ks,0) {flags=3; idx=0;};

  virtual int add(void *item,void *key) {store[idx++]=item;};
private:
  void* store[5];
  int idx;
};

class avlSet:public set {
public:
  avlSet(int is, int ks):set(is,ks,0) {flags=2;};

  virtual int add(void* item,void *key);
  virtual int del(void* item,void *key);
  virtual void* find(void* key);
private:
  void *root;
};

int avlSet::add(void* item,void *key)
{
  root=item;
}

int avlSet::del(void* item,void* key)
{
  root=0;
}

void* avlSet::find(void *key)
{
  return root;
}

int main()
{
  int x;
  avlSet myset(1,2);
  set &yourset=(set &)myset;
 
  //  yourset=(const set&)&myset;

  yourset.add(&x,0);
 
  myset.add(&x,0);
  if (&x==myset.find(0))
    myset.del(0,0);
 


}
