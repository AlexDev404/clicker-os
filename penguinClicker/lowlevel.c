#include <sys/global.h>
#include <sys/interrpt.h>
#include <sys/krefs.h>
#include <mem/lostzone.h>
#include <sys/showinfo.h>

void irqSetHandler(int intno, irqHandler *toset,
		   int(*code)(int,void*), void *data,
		   irqFlags flags, int priority) {
  printf("IRQ: setting handler %x = {code=%x, data=%x} for interrupt %x\n",
	 toset,code,data,intno);
}

/*! remove a handler from a list */
void irqRemoveHandler(int intno, irqHandler *toset) {
  printf("IRQ: removing handler %x for interrupt %x\n",toset,intno);
}




	 
kStatus krt_new(kRefTable *me){
  printf("new Reftable %x",me);
}
void krt_kill(kRefTable *me){
  printf("killing RefTable %x",me);
}
int krtRegister(kRefTable *me,int *addr) {
  printf("Reftable %x: registers %x",me,addr);
}
void krtUnregister(kRefTable *me,int *addr) {
  printf("RefTable %x: unregisters %x",me,addr);
}

/*
  void *mmPtr asm("mmPtr");
  mmObject MemMap asm("MemMap");
*/

struct nfoStatus nfoState;
console *debugCon;
