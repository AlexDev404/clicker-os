/*****************************************************
 ** Simulation de la MemoryMap.                     **
 **-------------------------------------------------**
 *****************************************************/
#include <sys/global.h>
#include <einstein.h>
#include <lostzone.h>

#define SIM_MEMORY 256
#define SIM_KERNEL 16

char usage[SIM_MEMORY] asm("mmPtr");

void fake_page()
{
  int pos,attr;
  asm volatile("nop":"=b"(pos),"=a"(attr));
  usage[pos]=attr;
}

void fake_area()
{
  int pos,attr,size;
  asm volatile("nop":"=a"(attr),"=b"(pos),"=c"(size));
  for (pos=pos<<12;size;size--,pos++) {
    usage[pos]=attr;
  }
}

mmFoundFct *mmCustomCode;
void *mmCustomData;
void fake_seek(int (*found)(),mmAttrib t) asm("mmSeekPage");
void fake_seek(int (*found)(),mmAttrib t)
{
  int i;
  enter(DBMAIN,"fake_seek");
  printf("request for a page of type %i\n",t);
  for (i=0;i<SIM_MEMORY;i++) {
    sign("%c",'a'+usage[i]);
    if (usage[i]==t && mmCustomCode(i,mmCustomData)) {
      sign("page %i accepted",i);
      break;
    }
  }
  if (i==SIM_MEMORY) fatal("simulated memmap too small :(");
  leave();
}


void fake_fresh()
{
  error("mmFresh is not simulated!");
}

void _mmDefltFound()
{
  error("what are you doing in this internal function ??");
}



mmObject MemMap asm("MemMap");


mmInit()
{
  int i;
  enter(DBSUB,"MemMap simulator::init");
  code32a=(void*)calloc(256,4096);
  printf("code32a simulates 1Mb of memory from %x\n",code32a);
  printf("%i bytes of KERNEL memory\n",SIM_KERNEL*4096);
  for (i=0;i<SIM_KERNEL;i++) usage[i]=mmSYSFREE;
  for(;i<256;i++) usage[i]=mmUSERFREE;
  printf("absolute(0)=%x, absolute(64K)=%x\n",l2a((void*)0),l2a((void*)65536));
  MemMap=(mmObject){area:fake_area, seek:fake_seek, 
		    page:fake_page, fresh:fake_fresh};  
}
