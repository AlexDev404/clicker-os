/*************************************************************************
 ** PS/2 Mouse Driver.                                                  **
 **---------------------------------------------------------------------**
 ** write something interesting...                                      **
 **---------------------------------------------------------------------**
 ** Initial release : 15.02.05 : whyme_t importing SANiK code           **
 *************************************************************************/
@plugin "client.pl","symbols.pl"

#include <sys/global.h>
#include <sys/display.h>

#include <sys/global.h>
#include <sys/interrpt.h>

irqHandler mouseHandler={pname:"Mouse"};

typedef struct mouseDevice{
byte cycle;
byte byte[3];
int x;
byte xDelta ;
int y;
byte yDelta ;
}mouseDevice ;

mouseDevice mouse ;

#define WIDTH 79
#define HEIGHT 23

//Mouse functions
int _mouseHandler(int no, void *data)
{
  struct mouseDevice *d=(struct mouseDevice*)data ;
  switch(d->cycle)
  {
    case 0:
      d->byte[0]=inb(0x60);
      d->cycle++;
      break;
    case 1:
      d->byte[1]=inb(0x60);
      d->cycle++;
      break;
    case 2:
      d->byte[2]=inb(0x60);
      d->xDelta = d->byte[1];
      d->yDelta = d->byte[2];

      d->x += d->xDelta ;
      /*if(d->x < 0)
        d->x = 0 ;
      else if (d->x > WIDTH)
        d->x = WIDTH ;*/

      d->y -= d->yDelta ;
      /*if(d->y < 0)
        d->y = 0 ;
      else if(d->y > HEIGHT)
        d->y = HEIGHT ;*/

      d->cycle=0;
      break;
  }
  kprint("%C",CON_CLEAR) ;
  kprint("%C%2i:%2i[%2i:%2i]",CON_GOTO(0,0),d->x,d->y,d->xDelta,d->yDelta) ;
  kprint("%C%C@",CON_COLOR(d->byte[0],BLACK),CON_GOTO(d->x,d->y)) ;
}

void mouse_wait(byte a_type)
{
  dword _time_out=100000;
  if(a_type==0)
  {
    while(_time_out--) //Data
    {
      if((inb(0x64) & 1)==1)
      {
        return;
      }
    }
    kprint("!") ;
    return;
  }
  else
  {
    while(_time_out--) //Signal
    {
      if((inb(0x64) & 2)==0)
      {
        return;
      }
    }
    kprint("!") ;
    return;
  }
}

void mouse_write(byte a_write)
{
  //Wait to be able to send a command
  mouse_wait(1);
  //Tell the mouse we are sending a command
  outb(0xD4,0x64);
  //Wait for the final part
  mouse_wait(1);
  //Finally write
  outb(a_write,0x60);
  kprint("Host:  %2x\n",a_write) ;
}

byte mouse_read()
{
  //Get's response from mouse
  byte x ;
  mouse_wait(0);
  x=inb(0x60) ;
  kprint("Mouse: %2x\n",x) ;
  return x ;
}

kStatus init(void)
{
  byte _status;
  mouse.x = 0 ;
  mouse.y = 0 ;
  mouse.xDelta = 0 ;
  mouse.yDelta = 0 ;
  kprint("PS/2 Auxiliary Port driver\n");

  //Enable the auxiliary mouse device
  mouse_wait(1);
  outb(0xA8,0x64);

  //Enable the interrupts
  mouse_wait(1);
  outb(0x20,0x64);
  mouse_wait(0);
  _status=(inb(0x60) | 2);
  mouse_wait(1);
  outb( 0x60,0x64);
  mouse_wait(1);
  outb(_status, 0x60);

  //looking at http://www.computer-engineering.org/ps2mouse/
  mouse_write(0xFF) ;
  mouse_read() ; //acknowledge
  mouse_read() ; //self-test passed
  mouse_read() ; //mouse ID


  //Tell the mouse to use default settings
  mouse_write(0xF6);
  mouse_read();  //Acknowledge

  //Enable the mouse
  mouse_write(0xF4);
  mouse_read();  //Acknowledge

  kprint("Setting Handler..") ;
  irqSetHandler(irq(12),&mouseHandler,
		_mouseHandler,(void*)(&mouse),
		IRQ_ACTIVE | IRQ_LEVELBLOCK,IRQ_PNORMAL);
  kprint("done!\n") ;
  return SUCCESS ;
}
