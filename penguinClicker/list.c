#include <sys/global.h>
#include <koLib/list.h>
#include <sys/kalloc.h>
cmControl trick;
cmControl *kolistCellProvider=&trick;

void *koListNew(cmControl *me){
  return kalloc(KMEM_USER,sizeof(koList));
}

void koListFree(cmControl *me, void *x) {
  kfree(x);
}

koListInit() {
  trick=(cmControl){
    cellsize:sizeof(koList),
    new:koListNew,
    free:koListFree,
  };
}
