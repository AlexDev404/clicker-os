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
#include <api/ioinput.api>

#define STR(x) (unsigned)x,sizeof(x)
#define WORD(__w) (__w[0]+256*__w[1]+65536*__w[2]+65536*256*__w[3])

#define OPEN 1

void init()
{
  unsigned video=
    syscall4(0,OPEN,WORD("KSRV"),STR("dev.display:modes"),1);
  unsigned mport=
    syscall1(0,OPEN,WORD("port"));
  unsigned mouse=
    syscall4(0,OPEN,WORD("KSRV"),STR("dev.input:pointing"),1);
  unsigned modes=
    syscall3(0,OPEN,WORD("KNAM"),STR("system.device.display.pci.vga0.config.modes"));
  
  unsigned char *vram=(unsigned char*)0xcafebabe;
  unsigned row,col;
  unsigned videomode=0;

  font_init();

  if (!video || !mouse || !modes) *((unsigned*)0xdeadbeaf)=1;

  {
    unsigned success;
    asm volatile("int $0x31":"=a"(success),"=b"(videomode):
		 "0"(modes+0x10000),"1"("l800x600x24-col"),"c"(sizeof("l800x600x24-col")));
  }

  {
    struct dev__input_pointing_listen_msg m={
      dev:1,
      port:mport,
    };
    syscall2(mouse, __DEV__INPUT_POINTING_LISTEN, (unsigned) &m, sizeof(m));
  }
  {
    unsigned code,time,d0,d1;
    /* wait for a mouse event before we switch mode ... */
    while (!(code==1 && d0==4))
      sysrecv4(mport,&code,&time,&d0,&d1);
    
  }
  {
    struct dev__display_modes_setMode_msg m={
      mode:videomode
    };
    if (syscall2(video,__DEV__DISPLAY_MODES_SETMODE, (unsigned)&m, sizeof(m))==KDSE_OK)
      vram=m.vram;
  }
  if (!video) *((unsigned*)0xdeadbeaf)=2;
  
  {
    unsigned char *vr=vram;
    for (row=0;row<600;row++) {
      for (col=0;col<800;col++,vr+=3) {
	vr[0]=255;
	vr[1]=(row+col)/12;
	vr[2]=44+row/22;
      }
    }
  }

  stupid_test(vram,0,0,0);
  font_test(vram);
  {
    int i;
    int x=400,y=300;
    for(i=0;;i++) {
      int code,d0,d1,extra;
      unsigned char c;
      sysrecv4(mport,&code,&extra,&d0,&d1);
      if (code==2) {
	x+=d0; y-=d1;
      } 

      c=(code&128)?127:255;
      stupid_test(vram,(code&4)?c:0, (code&2)?c:0, (code&1)?c:0);
      
      c=(d0&128)?127:255;
      stupid_test(vram+16*3,(d0&4)?c:0, (d0&2)?c:0, (d0&1)?c:0);
      
      c=(d1&128)?127:255;
      stupid_test(vram+32*3,(d1&4)?c:0, (d1&2)?c:0, (d1&1)?c:0);

      c=(extra&128)?127:255;
      stupid_test(vram+48*3,(extra&4)?c:0,
		  (extra&2)?c:0,
		  (extra&1)?c:0);
      
      if (x<0) x=0;
      if (x>800) x=800;
      if (y<0) y=0;
      if (y>600) y=600;
      stupid_test(vram+x*3+y*2400,255,i&255,i&255);
    }
  }
}
