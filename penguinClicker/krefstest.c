#include <sys/global.h>
#include <sys/krefs.h>

int table[64];
kRefTable krt;

void* _alloc(void *m,int size,...)
{
  return (void*)calloc(size,1);
}

void _free(void *m,void *p)
{
  cfree(p);
}

int main() {
  int i;
  dbInit();
  enter(DBMAIN,"main");

  kmRegister("calloc",KMEM_KERNEL,(void*)1,(~0)-1,NULL,_alloc,_free);
 
  krt_new(&krt);

  sign(" registering evens\n");
  for(i=0;i<64;i+=2)
    table[i]=krtRegister(&krt,&(table[i]));
  
  sign(" checking all\n");
  for(i=0;i<64;i++)
    if (krtCheck(&krt,&(table[i]))) printf("[%i]",i);

  sign(" unregistering\n");
  for(i=0;i<64;i+=2)
    if (i%8) krtUnregister(&krt,&(table[i]));
  
  sign("checking all\n");
  for(i=0;i<64;i++)
    if (krtCheck(&krt,&(table[i]))) printf("[%i]",i);
  
  sign("unregistering more\n");
  for(i=0;i<64;i++)
    krtUnregister(&krt,&(table[i]));
  
  leave();
}
