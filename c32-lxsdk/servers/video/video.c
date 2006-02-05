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

#include "screen.h"

#define STR(x) (unsigned)x,sizeof(x)
#define WORD(__w) (__w[0]+256*__w[1]+65536*__w[2]+65536*256*__w[3])

#define OPEN 1
#define THISPROCESS 0
#define newKSRV(itfname, prefs) syscall4(THISPROCESS,OPEN, WORD("KSRV"),STR(itfname),prefs)
#define newKNAM(where) syscall3(THISPROCESS,OPEN,WORD("KNAM"),STR(where))


#define newPort() syscall1(THISPROCESS,OPEN,WORD("port"))
#define PORT_GETID 1
#define portID(resource) syscall1(resource,PORT_GETID,0)

typedef unsigned khandle;

khandle video, mouse, modes, mportres, logportres, logstream, test;
unsigned videomode;

void init()
{
  unsigned mport;
  unsigned char *vram=(unsigned char*)0xcafebabe;
  unsigned row,col;
  static unsigned videomode=0;
  unsigned pixwidth, pitch;
  extern struct screen_ops Screen24, Screen32;
  struct screen_ops *screen;

  video=newKSRV("dev.display:modes",1);
  mouse=newKSRV("dev.input:pointing",1);
  modes=newKNAM("system.device.display.pci.vga0.config.modes");
  mportres=newPort();
  logportres=newPort();
  logstream=syscall5(0,OPEN,WORD("STRM"),
			      32768, /* window size = 32K */
			      65536, /* pool size = 64K */
			      1, /* mode = reader */
			      portID(logportres)
			      );

  test=syscall1(0,OPEN,WORD("uts2"));

  font_init();

  if (!video || !mouse || !modes) *((unsigned*)0xdeadbeaf)=1;

  /** asks for the port id under the given 'port' resource */
  mport=portID(mportres);


  /** attempt to get the video mode for '800x600x24' or '800x600x32' using
   *  lookup into "vga0.config.modes"
   */
  {
    unsigned success;
    asm volatile("int $0x31":"=a"(success),"=b"(videomode):
		 "0"(modes+0x10000),"1"("800x600x24-col"),"c"(sizeof("800x600x24-col")));
    if (success) screen=&Screen24;
    else {
      asm volatile("int $0x31":"=a"(success),"=b"(videomode):
		   "0"(modes+0x10000),"1"("800x600x32-col"),"c"(sizeof("800x600x32-col")));
      if (success) screen=&Screen32;
    }
  }


  /** tell the pointing device to forward messages to the mouse port. */
  {
    struct dev__input_events_listen_msg m={
      dev:1,
      port:mport,
    };
    syscall2(mouse, __DEV__INPUT_EVENTS_LISTEN, (unsigned) &m, sizeof(m));
  }

 /** ask for stream's port id and add it to the list of ports watched 
   *  by mportres ... */

  {
    unsigned stream_port_id=syscall0(logstream,0);
    syscall1(mportres,3,stream_port_id);
  }

  {
    unsigned code,time,d0,d1;
    /* wait for a mouse event before we switch mode ... */
    while (!(code==1 && d0==4))
      //sysrecv4(mport,&code,&time,&d0,&d1);

      /* re-writing 'recv' using the SystemResource" interface. */
      asm volatile("int $0x31":"=a"(d1),"=b"(code),"=d"(time),"=c"(d0):
		   "0"(mportres+0x20000));
    
  }

  /** and now, issue the "uname" command to receive data on the logstream :) */
  syscall0(test,4);
  

  {
    struct dev__display_modes_setMode_msg m={
      mode:videomode
    };
    if (syscall2(video,__DEV__DISPLAY_MODES_SETMODE, (unsigned)&m, sizeof(m))==KDSE_OK)
      vram=m.vram;
  }
  if (!video) *((unsigned*)0xdeadbeaf)=2;


  /* fill screen with raster ... */  
  if (screen==&Screen24) {
    unsigned char *vr=vram;
    pixwidth=3;
    pitch=2400;
    for (row=0;row<600;row++) {
      for (col=0;col<800;col++,vr+=pixwidth) {
	vr[0]=255;
	vr[1]=(row+col)/12;
	vr[2]=44+row/22;
      }
    }
  } else {
    unsigned char *vr=vram;
    pixwidth=4;
    pitch=3200;
    for (row=0;row<600;row++) {
      for (col=0;col<800;col++,vr+=pixwidth) {
	vr[0]=255;
	vr[1]=(row+col)/12;
	vr[2]=44+row/22;
      }
    }
  }

  screen->fillrect(vram,0,0,0,8,8);
  font_test(vram,screen);
  {
    int i;
    int x=400,y=300;
    for(i=0;;i++) {
      int code,d0,d1,extra;
      unsigned char c;
//      sysrecv4(mport,&code,&extra,&d0,&d1);
      asm volatile("int $0x31":"=a"(d1),"=b"(code),"=d"(extra),"=c"(d0):
		   "0"(mportres+0x20000));

      if (code==2) {
	x+=d0; y-=d1;
      } 

      c=(code&128)?127:255;
      screen->fillrect(vram,(code&4)?c:0, (code&2)?c:0, (code&1)?c:0,8,8);
      
      c=(d0&128)?127:255;
      screen->fillrect(vram+16*pixwidth,(d0&4)?c:0, (d0&2)?c:0, (d0&1)?c:0,8,8);
      
      c=(d1&128)?127:255;
      screen->fillrect(vram+32*pixwidth,(d1&4)?c:0, (d1&2)?c:0, (d1&1)?c:0,8,8);

      c=(extra&128)?127:255;
      screen->fillrect(vram+48*pixwidth,(extra&4)?c:0,
		  (extra&2)?c:0,
		  (extra&1)?c:0,8,8);
      
      if (x<0) x=0;
      if (x>800) x=800;
      if (y<0) y=0;
      if (y>600) y=600;
      screen->fillrect(vram+x*pixwidth+y*pitch,255,i&255,i&255,8,8);
    }
  }
}
