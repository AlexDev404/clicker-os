/*************************************************************************
 ** PS/2 Keyboard Driver.                                                  **
 **---------------------------------------------------------------------**
 ** write something interesting...                                      **
 **---------------------------------------------------------------------**
 ** Initial release : 16.03.05 : whyme_t basic driver                   **
 *************************************************************************/
@plugin "client.pl","symbols.pl","driver.pl"

#include <sys/global.h>
#include <sys/display.h>
#include <sys/interrpt.h>
#include <sys/ports.h>
#include <sys/kvars.h>
#include <policy.h>
#include <api/ioman.sym>
#include <drivers.h>
#include <ioerror.h>

#define CHARACTER 0x3

using "dev.input":typing as in;

typedef struct ps2keyboardDevice{
   ioDriver head;
   ioDeviceNfo *dev;
   kport_id port ;
}ps2keyboardDevice;

ioPolicyInfo *policy_ptr;
kdsImplement *server_ptr;

@driver {
  bus:"ps2";
  support: "input-ps2keyboard";
  provide: "input";
}

kdsService *inpService;

irqHandler keyboardHandler={pname:"Keyboard"};

server "dev.input" {
  implements typing {
    method listen(ps2keyboardDevice *dev, message m){
      enter(DBIO,"ps2keyboard::listen");
      dev->port = m->port;
      return intleave(KDSE_OK);
    }
  } 
  on wakeup(kdsImplement *imp, ioPolicyInfo *pol){
    enter(DBIO,"ps2keyboard::wakeup");
    policy_ptr=pol;
    server_ptr=imp;
    sign("policy_ptr %x server_ptr %x\n", &pol, &imp) ;
    anykey();
    leave();
  }
}

int _keyboardHandler(int no, void *data)
{
  struct ps2keyboardDevice *d=(struct ps2keyboardDevice*)data;
  unsigned scanCode;
  scanCode = inb(0x60);
  /* for testing...just send scancode for now */
  kpSend2(d->port,CHARACTER,uptime,scanCode) ;
  return SUCCESS ;
}


kStatus attachDevice(ioDeviceNfo *dev)
{
  ps2keyboardDevice *d=(void *)kalloc(KMEM_KERNEL,sizeof(ps2keyboardDevice));
  kMutex interrupts;
  enter(DBIO,"ps2keyboard::attachDevice");
  memset(d,0,sizeof(*d));
  d->dev=dev;
  d->head.id=*(unsigned*)dev->data;
  sign("adding instance for inp#%i",d->head.id);
  // anykey();
  kSysLock(&interrupts);
  irqSetHandler(irq(1),&keyboardHandler,_keyboardHandler,(void*)d,IRQ_ACTIVE|IRQ_LEVELBLOCK,IRQ_PNORMAL);
  kSysUnlock(&interrupts);
  ioAddInstance(policy_ptr, (ioDriver*) d, server_ptr);
  kprintc(&(banners[1]),"%C.:has keyboard:.",CON_GOTO(42,0),d->port);
  return intleave(SUCCESS);
}

ioDriverControl driver={
  attachDevice,
  NULL,
  NULL
};

kStatus init()
{
  enter(DBIO,"ps2keyboard::init");
  anykey();
  if (!(inpService=kdsLookup(NULL,"services.dev.input",NULL).ptr))
    {
      kprint("failed to find services.dev.input\n") ;
      return intleave(FAIL);
    }
  return intleave((kStatus) &driver);
}
