#include <sys/global.h>
#include <sys/kalloc.h>

typedef struct fakeManager {
  dword flags;
  int data[32];
} fakeManager;

void* fakeAlloc(void *m, int size,...)
{
  fakeManager *man=(fakeManager *)m;
  dword t;
  int i=0;
  enter(DBSUB,"fakeAlloc");
  sign("manager @%x, requested size is %x",man,size);
  
  if (size!=sizeof(int) || !man->flags) return xleave(void*,NULL);

  for(t=man->flags;t && !(t%2);t=t>>1) i++;
  sign("allocating slot %i",i);
  man->flags&=~(1<<i);
  if (!man->flags) kmSetFull(man,1);

  return xleave(void*,&(man->data[i]));
}

void fakeFree(void *m, void *ptr)
{
  fakeManager *man=(fakeManager *)m;
  dword t;
  int i=0;
  enter(DBSUB,"fakeFree");
  sign("manager @%x, releasing %x",man,ptr);
  
  i=((int*)ptr)-man->data;
  sign("releasing slot %i",i);
  if (!man->flags) kmSetFull(man,0);
  man->flags|=1<<i;
  
  leave();
}

struct cell {
  struct cell *next;
};

int main(int argc,char *argv[])
{
  fakeManager m1={0x0000000f};
  fakeManager m2={0x0000000f};  
  fakeManager m3={0x0000000f};  
  fakeManager m4={0x0000000f};

  struct cell *list=NULL;
  kStatus ok=SUCCESS;

  dbInit();

  enter(DBMAIN,"main");
  
  kmRegister("m1",KMEM_KERNEL,m1.data,128,&m1,fakeAlloc,fakeFree);
  kmRegister("m2",KMEM_USER,m2.data,128,&m2,fakeAlloc,fakeFree);
  kmRegister("m3",KMEM_USER|KMEM_ALIGNED,m3.data,128,&m3,fakeAlloc,fakeFree);
  kmRegister("m4",KMEM_KERNEL|KMEM_BUFFER,m4.data,128,&m4,fakeAlloc,fakeFree);

  sign("allocating user cells");
  while (ok) {
    struct cell* p;
    p=(struct cell*)kalloc(KMEM_USER,4);
    if (p) {
      p->next=list;list=p;
    }
    sign("(got %x)",p);
    ok=(p!=NULL);
  }
  ok=SUCCESS;
  sign("allocating kernel cells");
  while (ok) {
    struct cell* p;
    p=(struct cell*)kalloc(KMEM_KERNEL,4);
    if (p) {
      p->next=list;list=p;
    }
    sign("(got %x)",p);
    ok=(p!=NULL);
  }
  
  sign("releasing cells");
  while (list) {
    struct cell* p;
    p=list; list=list->next;
    kfree(p);
    sign(".");
  }
  sign("\n");
  leave();
}
