/*************************************************************************
 ** PCI peripherals detection.                                          **
 ** using PCI BIOS / type 1 access                                      **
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
byte mouse_cycle;
byte mouse_byte[3];
byte mouse_x;
byte mouse_y;
}mouseDevice ;

mouseDevice mouse ;

//Mouse functions
int _mouseHandler(int no, void *data)
{
  struct mouseDevice *d=(struct mouseDevice*)data ;
  kprint("***") ;
  switch(d->mouse_cycle)
  {
    case 0:
      d->mouse_byte[0]=inb(0x60);
      d->mouse_cycle++;
      break;
    case 1:
      d->mouse_byte[1]=inb(0x60);
      d->mouse_cycle++;
      break;
    case 2:
      d->mouse_byte[2]=inb(0x60);
      d->mouse_x=d->mouse_byte[1];
      d->mouse_y=d->mouse_byte[2];
      d->mouse_cycle=0;
      break;
  }
  kprint("(%2x:%2x)***\n",d->mouse_x,d->mouse_y) ;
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
        //kprint("*") ;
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
        //kprint("*") ;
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
  //kprint("write//stage1//") ;
  mouse_wait(1);
  //Tell the mouse we are sending a command
  //kprint("stage2//") ;
  outb(0x64, 0xD4);
  //Wait for the final part
  mouse_wait(1);
  //kprint("stage3//") ;
  //Finally write
  outb(0x60, a_write);
  kprint("Host:  %2x\n",a_write) ;
}

byte mouse_read()
{
  //Get's response from mouse
  byte x ;
  //kprint("read//stage1//") ;
  mouse_wait(0);
  //kprint("stage2//") ;
  x=inb(0x60) ;
  kprint("Mouse: %2x\n",x) ;
  return x ;
}

kStatus init(void)
{
  byte _status;
  kprint("PS/2 Auxiliary Port driver\n");

  //Enable the auxiliary mouse device
  mouse_wait(1);
  outb(0x64, 0xA8);

  //Enable the interrupts
  mouse_wait(1);
  outb(0x64, 0x20);
  mouse_wait(0);
  _status=(inb(0x60) | 2);
  mouse_wait(1);
  outb(0x64, 0x60);
  mouse_wait(1);
  outb(0x60, _status);

  //looking at http://www.computer-engineering.org/ps2mouse/
  //mouse_write(0xFF) ;
  //mouse_read() ; //acknowledge
  //mouse_read() ; //self-test passed
  //mouse_read() ; //mouse ID


  //Tell the mouse to use default settings
  mouse_write(0xF6);
  mouse_read();  //Acknowledge

  //Enable the mouse
  mouse_write(0xF4);
  mouse_read();  //Acknowledge

  kprint("Setting Handler..") ;
  irqSetHandler(irq(12),&mouseHandler,
		_mouseHandler,(void*)(&mouse),
		IRQ_ACTIVE | IRQ_LEVELBLOCK,13);
  kprint("done!\n") ;
  return SUCCESS ;
}
