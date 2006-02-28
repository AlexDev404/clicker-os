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
#define KNAMlookup(resource,name,type,value) asm volatile("int $0x31":"=a"(type),"=b"(value):"0"(resource+0x10000),"1"(name),"c"(sizeof(name)))

#define newPort() syscall1(THISPROCESS,OPEN,WORD("port"))
#define PORT_GETID 0
#define portID(resource) syscall1(resource,PORT_GETID,0)
#define PORTrecv4(resource,_code,_ex,_d0,_d1) asm volatile("int $0x31":"=a"(_d1),"=b"(_code),"=d"(_ex),"=c"(_d0):"0"(resource+0x20000):"%edi")



#define newReaderStream(winsize, poolsize, id) syscall5(0,OPEN,WORD("STRM"),winsize,poolsize, 1, id)


unsigned char* set_video_mode(unsigned videomode);
unsigned get_screen(struct screen_ops** scrn);

void dump_buttons(struct screen_ops* screen, unsigned char *vram, unsigned pixwidth, unsigned pitch,
		  unsigned code, unsigned extra, unsigned d0, unsigned d1);
void fill_background(unsigned char *vr, unsigned pixwidth, unsigned pitch,
		     unsigned x0,unsigned y0, unsigned x1,unsigned y1);
void wait_mouse_button(unsigned mportrest);
unsigned mouse_setup(unsigned mportres, unsigned mousesvc);

volatile unsigned ready=0;


typedef unsigned khandle;

khandle video, mouse, modes, mportres, logportres, logstream, test;

extern struct screen_ops Screen24, Screen32;
unsigned char *vram=(unsigned char*)0xcafebabe, *data=(unsigned char*)0xda7ada7a;

extern cfont embedded;

//! background thread will change this once port is ready.
volatile fg2bgportres=0x1337da7a;




/** SCREEN-RELATED VARIABLES **/
static unsigned videomode=0;
unsigned pixwidth, pitch;
struct screen_ops *screen;

/** THE PROGRAM PROPER **/
void init()
{
  unsigned mport;
  unsigned fg2bg=0;

  video=newKSRV("dev.display:modes",1);
  mouse=newKSRV("dev.input:pointing",1);
  modes=newKNAM("system.device.display.pci.vga0.config.modes");
  mportres=newPort();
  logportres=newPort();
  logstream=newReaderStream(32768,65536, portID(logportres));
  test=syscall1(0,OPEN,WORD("uts2"));

  font_init();

  if (!video || !mouse || !modes) *((unsigned*)0xdeadbeaf)=1;


  /** attempt to get the video mode for '800x600x24' or '800x600x32' using
   *  lookup into "vga0.config.modes"
   */
  videomode = get_screen(&screen);
  
  mport = mouse_setup(mportres,mouse);

 /** ask for stream's port id and add it to the list of ports watched 
  *  by mportres ... */
  {
    unsigned stream_port_id=syscall0(logstream,0);
    syscall1(mportres,3,stream_port_id);
  }



  wait_mouse_button(mportres);

  if (!fg2bg && fg2bgportres!=0x1337da7a)
    fg2bg=portID(fg2bgportres);
  if (fg2bg) {
    // send the 'screen repaint' command to background thread.
    // a 'green' block means we sent the message succesfully.
    syssend4(fg2bg,-1,-1,-1,-1);
  }

  vram = set_video_mode(videomode);
  /** and now, issue the "uname" command to receive data on the logstream :) */
  syscall1(test,4,logstream);
  {
    // three pages: 'welcome message', log and showinfo buffers
    unsigned args[]={3,0};
    /* STREAM_READER_API = 3
       KSREADOPS_CHECK   = 4
    */
    syscall3(logstream,3,4,STR(args));
    // get the window.
    data=syscall0(logstream,4);
  }

  /* fill screen with raster ... */  
  if (screen==&Screen24) {
//    unsigned char *vr=vram;
    pixwidth=3;
    pitch=2400;
    
    fill_background(vram,3,2400,0,0,800,600);
  } else {
    unsigned char *vr=vram;
    pixwidth=4;
    pitch=3200;

    fill_background(vram,4,3200,0,0,800,600);
  }

  screen->fillrect(vram,0,0,0,8,8);
  ready=1;
  font_test(vram,screen);
  {
    int i;
    int x=400,y=300;
    for(i=0;;i++) {
      int code,d0,d1,extra;
//      unsigned char c;
//      sysrecv4(mport,&code,&extra,&d0,&d1);
/*      asm volatile("int $0x31":"=a"(d1),"=b"(code),"=d"(extra),"=c"(d0):
		   "0"(mportres+0x20000));*/
      PORTrecv4(mportres,code,extra,d0,d1);

      if (code==2) {
	fill_background(vram,pixwidth,pitch,x,y,x+8,y+8);
	x+=d0; y-=d1;

	if (x<0) x=0;
	if (x>800) x=800;
	if (y<0) y=0;
	if (y>600) y=600;
	screen->fillrect(vram+x*pixwidth+y*pitch,255,i&255,i&255,8,8);
	screen->fillrect(vram,255,0,0,8,8);
	
      } else {
	if (!fg2bg && fg2bgportres!=0x1337da7a)
	  fg2bg=portID(fg2bgportres);
	if (fg2bg) {
	  // send the 'screen repaint' command to background thread.
	  // a 'green' block means we sent the message succesfully.
	  //	  screen->fillrect(vram,0,255,0,8,8);
	  dump_buttons(screen,vram/*+10*pitch*/,pixwidth,pitch,code,extra,d0,d1);
    	  syssend4(fg2bg,code,extra,d0,d1);
	} else {
	  screen->fillrect(vram,255,0,0,8,8);
	}	  
      }
    }
  }
}

// this is the "worker thread" function.
void repaintscreen()
{
  int code,d0,d1,extra;
  fg2bgportres=newPort();

  while (!ready)
    PORTrecv4(fg2bgportres,code,extra,d0,d1);
  screen->fillrect(vram+20*pitch,0,255,0,8,8);
  
  while(1) {
    unsigned r,c;
    
    ready=ready << 4;
    ready|=2;
    
    PORTrecv4(fg2bgportres,code,extra,d0,d1);
    screen->fillrect(vram+20*pitch,0,0,255,8,8);

    ready++;
    dump_buttons(screen,vram+10*pitch,pixwidth,pitch,code,extra,d0,d1);
    if (code==1 && d0==3) {
      unsigned char *tv=data+0x1000;
      ready=8;
      for (r=0;r<25;r++) {
	for (c=0;c<80;c++) {
	  if (*tv < 127 && *tv)
	    screen->drawchar(vram+pixwidth*80*(*(tv+1)),vram,
			     100+c*8,300+r*8,&embedded,*tv);
	  else 	
	    screen->fillrect(vram+(100+c*8)*pixwidth+(300+r*8)*pitch,0,0,0,8,8);
	  
	  tv+=2;
	}
      }
      ready++;
    }
    else if (code==1 && d0==1) {
      unsigned char *tv=data+0x2000;
      ready=12;
      for (r=0;r<25;r++) {
	for (c=0;c<80;c++) {
	  if (*tv<127 && *tv)
	    screen->drawchar(vram+16001+(*(tv+1)),vram,
			     100+c*8,300+r*8,&embedded,*tv);
	  else 	
	    screen->fillrect(vram+(100+c*8)*pixwidth+(300+r*8)*pitch,0,0,0,8,8);
	  
	  tv+=2;
	}
      }
      ready++;
    }
    screen->fillrect(vram+20*pitch,0,0,0,8,8);
    ready++;
  }
}



unsigned get_screen(struct screen_ops** scrn)
{
  unsigned success;
  unsigned videomode;
  KNAMlookup(modes,"800x600x24-col",success,videomode);
  if (success) *scrn=&Screen24;
  else {
    KNAMlookup(modes,"800x600x32-col",success,videomode);
    
    if (success) *scrn=&Screen32;
  }
  return videomode;
}

unsigned char* set_video_mode(unsigned videomode)
{
  unsigned char *vram=(unsigned char*)0xcafebabe;
  struct dev__display_modes_setMode_msg m={
    mode:videomode
  };
  if (syscall2(video,__DEV__DISPLAY_MODES_SETMODE, (unsigned)&m, sizeof(m))==KDSE_OK)
    vram=m.vram;
  if (!video) *((unsigned*)0xdeadbeaf)=2;
  return vram;
}


unsigned mouse_setup(unsigned mportres, unsigned mousesvc)
{
  /** asks for the port id under the given 'port' resource */
  unsigned mport=portID(mportres);
  
  /** tell the pointing device to forward messages to the mouse port. */
  struct dev__input_events_listen_msg m={
    dev:1,
    port:mport,
  };
  syscall2(mousesvc, __DEV__INPUT_EVENTS_LISTEN, (unsigned) &m, sizeof(m));
  return mport;
}



void wait_mouse_button(unsigned mportrest)
{
  unsigned code,time,d0,d1;
  /* wait for a mouse event before we switch mode ... */
  while (!(code==1 && d0==4))
    PORTrecv4(mportres,code,time,d0,d1);
}

// pitch is the amount of _bytes_ per row
// pixwidth is the amount of bytes per pixel.



void fill_background(unsigned char *vr, unsigned pixwidth, unsigned pitch,
		     unsigned x0,unsigned y0, unsigned x1,unsigned y1)
{
  unsigned adjust = pitch - ((x1-x0)*pixwidth);
  unsigned row, col;
  vr = vr + y0*pitch + x0*pixwidth;

  for (row=y0;row<y1;row++) {
    unsigned g=row/12;
    unsigned r=row/22;
    for (col=x0;col<x1;col++,vr+=pixwidth) {
      unsigned countdown=12;
      vr[0]=255;                // Blue
      vr[1]=g;       // Green?
      vr[2]=44+r;          // Red ?
      if (!(--countdown)) {
	countdown=12;
	g++;
      }
    }
    vr += adjust;
  }
}

void dump_buttons(struct screen_ops* screen, unsigned char *vram, unsigned pixwidth, unsigned pitch,
		  unsigned code, unsigned extra, unsigned d0, unsigned d1)
{
  unsigned c;
  c=(code&128)?127:255;
  screen->fillrect(vram,(code&4)?c:0, (code&2)?c:0, (code&1)?c:0,8,8);
  
  c=(extra&128)?127:255;
  screen->fillrect(vram+16*pixwidth,(extra&4)?c:0,
		   (extra&2)?c:0,
		   (extra&1)?c:0,8,8);  

  c=(d0&128)?127:255;
  screen->fillrect(vram+32*pixwidth,(d0&4)?c:0, (d0&2)?c:0, (d0&1)?c:0,8,8);
  
  c=(d1&128)?127:255;
  screen->fillrect(vram+48*pixwidth,(d1&4)?c:0, (d1&2)?c:0, (d1&1)?c:0,8,8);
  
  
}

