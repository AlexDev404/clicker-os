/*************************************************************************
 ** PS/2 Mouse Driver.                                                  **
 **---------------------------------------------------------------------**
 ** write something interesting...                                      **
 **---------------------------------------------------------------------**
 ** Initial release : 15.02.05 : whyme_t importing SANiK code           **
 ** Latest release:   09.03.05 : whyme_t converting to driver + ports   **
 *************************************************************************/
@plugin "client.pl","symbols.pl","driver.pl"

using "dev.input":pointing as in;

#include <sys/global.h>
#include <sys/display.h>
#include <sys/interrpt.h>
#include <sys/ports.h>
#include <policy.h>
#include <api/ioman.sym>

#define ENABLE              0xF4
#define RESET               0xFF
#define SELFTEST_PASS       0xAA
#define SET_DEFAULTSETTINGS 0xF6
#define SET_SAMPLERATE      0xF3
#define GET_STATUS          0xE9
#define ACKNOWLEDGE         0xFA

typedef struct ps2mousePacket{
  union {
    struct {
      unsigned yOverflow : 1 ;
      unsigned xOverflow : 1 ;
      unsigned ySign : 1 ;
      unsigned xSign : 1 ;
      unsigned       : 1 ;
      unsigned midBtn : 1 ;
      unsigned rightBtn : 1 ;
      unsigned leftBtn : 1 ;
    } extra ;
    byte b ;
  } info ;
  byte xMovement ;
  byte yMovement ;
} ps2mousePacket;

typedef struct ps2mouseDevice{
  ioDriver head;
  ioDeviceNfo *dev;
  kport_id port;
  byte cycle ;
  ps2mousePacket packet ;
} ps2mouseDevice;

ioPolicyInfo *policy_ptr;
kdsImplement *server_ptr;

@driver ps2mouse={
  bus:"pci";
  support: "ps2mouse";
}

kdsService *inpService;

irqHandler mouseHandler={pname:"Mouse"};

server "dev.input" {
  implements pointing {
    method listen(ps2mouseDevice *dev, message m){
      enter(DBIO,"ps2mouse::listen");
      dev->port = m->port;
      return intleave(KDSE_OK);
    }
  } 
  on wakeup(kdsImplement *imp, ioPolicyInfo *pol){
    enter(DBIO,"ps2mouse::wakeup");
    policy_ptr=pol;
    server_ptr=imp;
    sign("policy_ptr %x server_ptr %x\n", &pol, &imp) ;
    anykey();
    leave();
  }
}

void mouse_wait(byte a_type)
{
  dword _time_out=100000;
  if(a_type==0){
    while(_time_out--) //Data
      if((inb(0x64) & 1)==1)
        return;
    return;
  } else{
    while(_time_out--) //Signal
      if((inb(0x64) & 2)==0)
        return;
    return;
  }
}

void mouse_write(byte a_write)
{
  mouse_wait(1);
  outb(0xD4,0x64);
  mouse_wait(1);
  outb(a_write,0x60);
}

byte mouse_read()
{
  mouse_wait(0);
  return inb(0x60) ;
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

kStatus mouse_setSampleRate(byte sampleRate) 
{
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

int _mouseHandler(int no, void *data)
{
  struct ps2mouseDevice *d=(struct ps2mouseDevice*)data ;
  switch(d->cycle)
  {
    case 0:
      d->packet.info.b=inb(0x60);
      d->cycle++;
      break;
    case 1:
      d->packet.xMovement=inb(0x60);
      d->cycle++;
      break;
    case 2:
      d->packet.yMovement=inb(0x60);
      d->cycle=0;
      if((d->packet.xMovement >0) || (d->packet.yMovement > 0))
        kpSend2(d->port,0,d->packet.xMovement,d->packet.yMovement);
      break;
  }
  return SUCCESS ;
}

kStatus attachDevice(ioDeviceNfo *dev)
{
  ps2mouseDevice *d=(void *)kalloc(KMEM_KERNEL,sizeof(ps2mouseDevice));
  enter(DBIO,"ps2mouse::attachDevice");
  d->dev=dev;
  //  d->pci=dev->data;
  d->head.id=*(unsigned*)dev->data;
  sign("adding instance for inp#%i",d->head.id);

  mouse_reset() ;
  mouse_enable() ;
  irqSetHandler(irq(12),&mouseHandler,_mouseHandler,(void*)(&d),IRQ_ACTIVE|IRQ_LEVELBLOCK,IRQ_PNORMAL);
  
  ioAddInstance(policy_ptr, (ioDriver*) d, server_ptr);
  return intleave(SUCCESS);
}

ioDriverControl driver={
  attachDevice,
  NULL,
  NULL
};

kStatus init()
{
  enter(DBIO,"ps2mouse::init");
  anykey();
  if (!(inpService=kdsLookup(NULL,"services.dev.input",NULL).ptr))
    {
      kprint("failed to find services.dev.input\n") ;
      return intleave(FAIL);
    }
  return intleave((kStatus) &driver);
}

