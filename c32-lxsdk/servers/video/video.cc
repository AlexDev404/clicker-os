/**************************************************
 ** Video Server -- very basic version           **
 **----------------------------------------------**
 ** just a sketch of what it will become         **
 **----------------------------------------------**
 ** Initial release : pype, 03.03.05             **
 *************************************************/
extern "C" {
#include <sys/ktypes.h>

#ifndef __GCC3__
#define AUTOSIZE 0
#else
#define AUTOSIZE
#endif

#include <c32/syscall.h>
#include <api/iodisplay.api>
#include <api/ioinput.api>
}

#include "kernel.hh"

#include "screen.hh"

void init()
{
  kernel::server video(STR("dev.display:modes"),1);
  kernel::server mouse(STR("dev.input:pointing"),1);
  kernel::namer modes(STR("system.device.display.pci.vga0.config.modes"));
  kernel::port mport;

  unsigned char *vram=(unsigned char*)0xcafebabe;
  unsigned row,col;
  unsigned videomode=0;
  unsigned pixwidth, pitch;

  video::screen *screen;
  video::font *myFont;
  

  if (!video || !mouse || !modes) *((unsigned*)0xdeadbeaf)=1;

  /** asks for the port id under the given 'port' resource */
  //  mport=portID(mportres);


  /** attempt to get the video mode for '800x600x24' or '800x600x32' using
   *  lookup into "vga0.config.modes"
   */
  /*  {
      unsigned success;
      asm volatile("int $0x31":"=a"(success),"=b"(videomode):
      "0"(modes+0x10000),"1"("800x600x24-col"),"c"(sizeof("800x600x24-col")));
      if (success) screen=&Screen24;
      else {
      asm volatile("int $0x31":"=a"(success),"=b"(videomode):
      "0"(modes+0x10000),"1"("800x600x32-col"),"c"(sizeof("800x600x32-col")));
      if (success) screen=&Screen32;
      }
      }*/
  videomode=modes.lookup(STR("800x600x24-col"));
  if (modes.success) {
    screen=video::screen::factory(24);
  } else {
    videomode=modes.lookup(STR("800x600x32-col"));
    if (modes.success) screen=video::screen::factory(32);
  }
  
  /** tell the pointing device to forward messages to the mouse port. */
  {
    struct dev__input_events_listen_msg m={
      dev:1,
      port:mport.self(),
    };
    mouse.invoke(__DEV__INPUT_EVENTS_LISTEN, &m, sizeof(m));
    //  syscall2(mouse, __DEV__INPUT_EVENTS_LISTEN, (unsigned) &m, sizeof(m));
  }
  {
    unsigned code,time,d0,d1;
    /* wait for a mouse event before we switch mode ... */
    while (!(code==1 && d0==4))
      mport.recv(&code,&time,&d0,&d1);
    
  }
  {
    struct dev__display_modes_setMode_msg m={
      mode:videomode
    };
    if (video.invoke(__DEV__DISPLAY_MODES_SETMODE, &m, sizeof(m))==KDSE_OK)
      vram=(unsigned char *)m.vram;
  }
  if (!video) *((unsigned*)0xdeadbeaf)=2;
  
  unsigned char *vr=vram;
  pixwidth=screen->pixwidth();
  pitch=screen->pitch();
  for (row=0;row<600;row++) {
    for (col=0;col<800;col++,vr+=pixwidth) {
      vr[0]=255;
      vr[1]=(row+col)/12;
      vr[2]=44+row/22;
    }
  }

  screen->fillrect(vram,0,0,0,8,8);
  font_test(vram,screen);
  {
    int i;
    int x=400,y=300;
    for(i=0;;i++) {
      unsigned int code,d0,d1,extra;
      unsigned char c;
      mport.recv(&code,&extra,&d0,&d1);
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
