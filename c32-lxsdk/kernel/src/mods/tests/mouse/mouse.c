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

#include <sys/ports.h>

#define ENABLE              0xF4
#define RESET               0xFF
#define SELFTEST_PASS       0xAA
#define SET_DEFAULTSETTINGS 0xF6
#define SET_SAMPLERATE      0xF3
#define GET_STATUS          0xE9
#define ACKNOWLEDGE         0xFA

irqHandler mouseHandler={pname:"Mouse"};

typedef struct mouseDevice{
byte cycle;
byte byte[3];
int x;
byte xDelta ;
int y;
byte yDelta ;
kport_id port ;
}mouseDevice ;

mouseDevice mouse ;

//Mouse functions
int _mouseHandler(int no, void *data)
{
  struct mouseDevice *d=(struct mouseDevice*)data ;
  switch(d->cycle)
  {
    case 0:
      d->byte[0]=inb(0x60);
      d->cycle++;
      kpPrepare(d->port,0) ;
      kpSend1(d->port,1,d->byte[0]);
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
      d->y -= d->yDelta ;
      d->cycle=0;
      kpPrepare(d->port,0) ;
      kpSend2(d->port,0,d->x,d->y);
      break;
  }
  //kprint("%C",CON_CLEAR) ;
  //kprint("%C%2i:%2i[%2i:%2i]",CON_GOTO(0,0),d->x,d->y,d->xDelta,d->yDelta) ;
  //kprint("%C%C@",CON_COLOR(d->byte[0],BLACK),CON_GOTO(d->x,d->y)) ;
  return SUCCESS ;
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
    //kprint("!") ;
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
    //kprint("!") ;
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
  //kprint("Host:  %2x\n",a_write) ;
}

byte mouse_read()
{
  //Get's response from mouse
  byte x ;
  mouse_wait(0);
  x=inb(0x60) ;
  //kprint("Mouse: %2x\n",x) ;
  return x ;
}

kStatus mouse_enable()
{
  byte result ;
  byte status ;
  log(KLOG_DEBUG,0,"Enabling the auxiliary mouse device") ;
  mouse_wait(1);
  outb(0xA8,0x64);
  log(KLOG_DEBUG,0,"Enabling the mouse interrupt") ;
  mouse_wait(1);
  outb(0x20,0x64);
  mouse_wait(0);
  status=(inb(0x60) | 2);
  log(KLOG_DEBUG,0,"Mouse status %2x",status) ;
  mouse_wait(1);
  outb( 0x60,0x64);
  mouse_wait(1);
  outb(status, 0x60);
  log(KLOG_DEBUG,0,"Sending mouse default settings command") ;
  mouse_write(SET_DEFAULTSETTINGS);
  result=mouse_read();
  if(result != ACKNOWLEDGE) // Acknowledge
  {
    log(KLOG_DEBUG,0,"Mouse did not acknowledge default settings command") ;
    return FAIL ;
  }
  log(KLOG_DEBUG,0,"Sending mouse enable command") ;
  mouse_write(ENABLE);
  result=mouse_read();
  if(result != ACKNOWLEDGE) // Acknowledge
  {
    log(KLOG_DEBUG,0,"Mouse did not acknowledge enable command") ;
    return FAIL ;
  }
  log(KLOG_DEBUG,0,"Mouse enabled") ;
  return SUCCESS ;
}

kStatus mouse_reset()
{
  byte result ;

  log(KLOG_DEBUG,0,"Sending mouse reset command") ;
  mouse_write(RESET) ;
  result = mouse_read() ;
  if(result != ACKNOWLEDGE) // Acknowledge
  {
    log(KLOG_DEBUG,0,"Mouse did not acknowledge reset command") ;
    return FAIL ;
  }
  result = mouse_read() ;
  if(result != SELFTEST_PASS) //self-test passed
  {
    log(KLOG_DEBUG,0,"Mouse did not pass self-test") ;
    return FAIL ;
  }
  result=mouse_read() ; //mouse ID
  log(KLOG_DEBUG,0,"Mouse sent ID %2x",result) ;
  return SUCCESS ;
}

kStatus mouse_setSampleRate(byte sampleRate) {
    byte ack ;
    log(KLOG_DEBUG,0,"Sending mouse set sample rate command") ;
    mouse_write(SET_SAMPLERATE) ;
    ack = mouse_read() ;
    if(ack != ACKNOWLEDGE){
        /* resend, flag error, etc */
        log(KLOG_DEBUG,0,"Mouse did not acknowledge set sample rate command") ;
        return FAIL ;
    }
    log(KLOG_DEBUG,0,"Sending mouse sample rate value %i",sampleRate) ;
    mouse_write(sampleRate) ;
    ack = mouse_read() ;
    if(ack != ACKNOWLEDGE){
        /* resend, flag error, etc */
        log(KLOG_DEBUG,0,"Mouse did not acknowledge sample rate %d",sampleRate) ;
        return FAIL ;
    }
    return SUCCESS ;
}

kStatus mouse_getStatus(/*mouseStatus* ms*/) {
    byte ack ;
    log(KLOG_DEBUG,0,"Sending mouse get status command") ;
    mouse_write(GET_STATUS) ;
    ack = mouse_read() ;
    if(ack != ACKNOWLEDGE){
        /* resend, flag error, etc */
        log(KLOG_DEBUG,0,"Mouse did not acknowledge get status command") ;
        return FAIL ;
    }
    /*debug kprint until mouseStatus struct made*/
    kprint("Mouse Status %i : %i : %i\n",mouse_read(),mouse_read(),mouse_read());
    return SUCCESS ;
}

/*
 mouse {
  enable,
  reset,
  resend,

  disableDataReporting,
  enableDataReporting,

  getDeviceId,
  getStatus,

  setDefaults,
  setSampleRate,
  setResolution,
  setScalling
}
*/

kStatus init(void)
{
  struct _Msg msg;
  kport_id port=kpDefault();

  mouse.x = 10 ;
  mouse.y = 10 ;
  mouse.port = port ;

  kprint("PS/2 Auxiliary Port driver\n");

  mouse_reset() ;
  mouse_enable() ;

  kprint("Setting Handler..") ;
  irqSetHandler(irq(12),&mouseHandler,
                _mouseHandler,(void*)(&mouse),
                IRQ_ACTIVE | IRQ_LEVELBLOCK,IRQ_PNORMAL);
  kprint("done!\n") ;

  while(1) {
  kpReceive(port, &msg);
  switch(msg.code){
    case 0:{
       log(KLOG_DEBUG,0,"mouse movmement {%i,%i}",msg.data[0],msg.data[1]);
      break ;
    }
    case 1:{
       log(KLOG_DEBUG,0,"mouse pressed {%i}",msg.data[0]);
      break ;
    }
  }

  }

  return SUCCESS ;
}
