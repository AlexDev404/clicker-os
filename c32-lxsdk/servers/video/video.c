/**************************************************
 ** Video Server -- very basic version           **
 **----------------------------------------------**
 ** just a sketch of what it will become         **
 **----------------------------------------------**
 ** Initial release : pype, 03.03.05             **
 *************************************************/
#include <sys/global.h>
#include <c32/syscall.h>
#include <api/iodisplay.api>
#define STR(x) (unsigned)x,sizeof(x)
#define WORD(__w) (__w[0]+256*__w[1]+65536*__w[2]+65536*256*__w[3])

#define OPEN 1

void init()
{
  unsigned video=
    syscall4(0,OPEN,WORD("KSRV"),STR("dev.display:modes"),1);
  unsigned char *vram;
  unsigned row,col;

  if (!video) *((unsigned*)0xdeadbeaf)=1;
  vram=(unsigned char *)
    syscall2(video,__DEV__DISPLAY_MODES_SETMODE, (int[]){0x115}, sizeof(int));

  if (!video) *((unsigned*)0xdeadbeaf)=2;
  
  for (row=0;row<600;row++) {
    for (col=0;col<800;col++,vram+=3) {
      vram[0]=0;
      vram[1]=(row+col)/25;
      vram[2]=44+row/30;
    }
  }
}
