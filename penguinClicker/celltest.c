#include <sys/global.h>
#include <sys/kalloc.h>
#include <sys/krefs.h>
#include <mem/cellman.h>

extern int reorder,pushback;

int cellnew=0,cellfree=0,blocfree=0,blocnew=0, ncell=0,nbloc=0;
int nbop=0;

typedef struct freecell {
  void *allocated;
  struct freecell *next;
} freecell;

freecell *freelist=NULL;

void* _alnalloc(void *m,int size,kmemProp p, int align)
{
  void *ret;
  freecell *cell;
  enter(DBMISC,"_alnalloc");
  if (p & KMEM_ALIGNED) {
    dword a=(dword)calloc(2,align);
    ret=(void*)(a&(~(align-1)))+align;
    if (a) {
      sign("got bloc %x -> aligned=%x\n",a,ret);
      cell=(freecell*)a;
      cell->allocated=ret;
      cell->next=freelist;
      freelist=cell;
      blocnew++;
      nbloc++;
      return xleave(void*,ret);
    }
    else return xleave(void*,NULL);
  }
  else return xleave(void*,calloc(size,1));
}
void* _alloc(void *m,int size,...)
{
  return (void*)calloc(size,1);
}

void _free(void *m,void *p)
{
  freecell *c,*d;
  enter(DBMEM|DBMISC,"_free");
  sign("free list = %x\n",freelist);
  for (c=freelist,d=NULL;c;d=c,c=c->next) {
    //    sign(".");
    if (c->allocated==p) {
      sign("found a match for allocated bloc %x @ %x\n",p,c);
      if (d) d->next=c->next;
      else freelist=c->next;
      blocfree++;
      nbloc--;
      cfree(c);
      p=NULL;
      break;
    }
  }
  sign("p is now %x\n",p);
  if (p) {cfree(p);}
  leave();
}

struct moKeys{
  dword base;
  dword size;
};

int moCompare(void *key1,void *key2) 
{
  struct moKeys *k1=( struct moKeys *)key1;
  struct moKeys *k2=( struct moKeys *)key2;

  if (k1->base+k1->size < k2->base) return -1;
  if  (k2->base+k2->size < k1->base) return 1;
  return 0;
}




int main(int argc,char *argv[]) 
{
  cmInit init={KMEM_KERNEL,KMEM_KERNEL,16,4096,2};
  cmControl *ctrl;
  freecell *list=NULL,*p;

  int a,x;
  int i;

  dbInit();
  enter(DBMAIN,"main");

  sign("registering callocator\n");
  kmRegister("calloc",KMEM_KERNEL|KMEM_ALIGNED,(void*)1,
	     (~0)-1,NULL,_alnalloc,_free);
  sign("creating cellMan object\n");
  ctrl=cellManNew(&init);

  sign("got controler %x\n",ctrl);
 
  sign("alloc test:");
  for (i=0;i<256;i++) {
    p=(freecell*) ctrl->new(ctrl);
    sign("(got %x)",p);
    p->next=list;
    list=p;
  }
  sign("ok\n");
  anykey();
  sign("free test:");
  
  for (p=list;p;p=list) {
    list=list->next;
    sign("(free %x)",p);
    ctrl->free(ctrl,p);
  }
  sign("ok\n");
  printf("+cell:%x\t -cell:%x\t +bloc:%x\t -bloc:%x (%x ordr, %x push)\n",
	 cellnew,cellfree,blocnew,blocfree,reorder,pushback);
  anykey();
  blocnew=0;blocfree=0;
  listCheck(ctrl->bloc.list);
  sign("random test\n");

  while(1) {
    a=random()%0xffff;
    x=random()%0xfff;
    nbop++;
    switch(a%200) {
    case 0 ... 30:
      p=(freecell*) ctrl->new(ctrl);
      listCheck(ctrl->bloc.list);
      sign("(got %x)",p);
      if (p) {
	p->next=list;
	list=p;
      }
      cellnew++;
      ncell++;
      break;
    case 45 ... 155:
      if (((nbop>>14)%2)) {
	 freecell *q;
	 for (p=list,q=NULL;x;x--)
	   if (p) {q=p; p=p->next;}
	   else {p=list; q=NULL; }
	 sign("releasing %x",p);
	 if (p) {
	   if (q) q->next=p->next;
	   else list=p->next;
	   ctrl->free(ctrl,p);
	   cellfree++;
	   ncell--;
	 }
      }
      else {
	  p=(freecell*) ctrl->new(ctrl);
	  //      listCheck(ctrl->bloc.list);
	  sign("(got %x)",p);
	  if (p) {
	    p->next=list;
	    list=p;
	  }
	  cellnew++;
	  ncell++;
      }
      break;
    case 156 ... 196: {
      freecell *q;
      for (p=list,q=NULL;x;x--)
	if (p) {q=p; p=p->next;}
	else {p=list; q=NULL; }
      sign("releasing %x",p);
      if (p) {
	if (q) q->next=p->next;
	else list=p->next;
	ctrl->free(ctrl,p);
		cellfree++;
		ncell--;
		//listCheck(ctrl->bloc.list);
      }
      break;
    }
    default:
      listCheck(ctrl->bloc.list);
      printf("+cell:%x\t -cell:%x\t #cell:%x\t +bloc:%x\t -bloc:%x "
	     "#bloc:%x (%x, %x) %i%%\n",
	     cellnew,cellfree,ncell,blocnew,blocfree,nbloc,
	     reorder,pushback,(100*ncell)/((nbloc*ctrl->bloc.cells)+1));
      break;
    }
  }
  leave();
}
