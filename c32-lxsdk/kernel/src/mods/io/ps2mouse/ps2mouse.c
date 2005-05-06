/*************************************************************************
 ** PS/2 Mouse Driver.                                                  **
 **---------------------------------------------------------------------**
 ** provide the "input:pointing" interface for PS2 mouse.               **
 **---------------------------------------------------------------------**
 ** Initial release : 15.02.05 : whyme_t importing SANiK code           **
 ** Latest release:   22.03.05 : whyme_t wait/write/read to bda scanner **
 *************************************************************************/
@plugin "client.pl","symbols.pl","driver.pl"

#include <sys/global.h>
#include <sys/display.h>
#include <sys/interrpt.h>
#include <sys/ports.h>
#include <sys/kvars.h>
#include <policy.h>
#include <api/ioman.sym>
#include <api/bdacore.sym>
#include <drivers.h>
#include <ioerror.h>

using "dev.input":pointing as in;

#define PRESSED 0x1
#define MOVING  0x2
#define SCROLLING 0x3

#define M_LFT_DN  0x2
#define M_LFT_UP  0x1

#define M_RHT_DN  0x4
#define M_RHT_UP  0x3

#define M_MID_DN  0x6
#define M_MID_UP  0x5

#define ENABLE              0xF4
#define RESET               0xFF
#define SELFTEST_PASS       0xAA
#define SET_DEFAULTSETTINGS 0xF6
#define SET_SAMPLERATE      0xF3
#define SET_SCALLING_1_1    0xE6
#define SET_SCALLING_2_1    0xE7
#define SET_RESOLUTION      0xE8
#define GET_STATUS          0xE9
#define GET_ID              0xF2
#define ACKNOWLEDGE         0xFA


typedef union ps2mousePacket{
    struct data{
       unsigned lft:1;
       unsigned rht:1;
       unsigned mid:1;
       unsigned reserved:1; /*always 1*/
       unsigned xSign:1;
       unsigned ySign:1;
       unsigned xOverflow:1;
       unsigned yOverflow:1;
       byte xMovement ;
       byte yMovement ;
       byte zMovement ; /* only when wheel activated */
    }data;
    byte raw[4] ;
}ps2mousePacket ;

typedef struct ps2mouseDevice{
   ioDriver head;
   ioDeviceNfo *dev;
   unsigned id ;
   unsigned lft:1;
   unsigned rht:1;
   unsigned mid:1;
   unsigned rate ;
   unsigned resolution;
   unsigned scalling;
   unsigned hasWheel:1;
   ps2mousePacket packet;
   byte bytes;
   kPort port;
}ps2mouseDevice ;

ioPolicyInfo *policy_ptr;
kdsImplement *server_ptr;

@driver {
  bus:"ps2";
  support: "input-ps2mouse","input-wheelmouse";
  provide: "input";
}

kdsService *inpService;

irqHandler mouseHandler={pname:"Mouse"};
void mouseWait(byte a_type);
void mouseWrite(byte a_write);
byte mouseRead();


static kStatus _setSampleRate(int value)
{
      byte ack ;
      log(KLOG_DEBUG,0,"Sending mouse set sample rate command") ;
      mouseWrite(SET_SAMPLERATE) ;
      ack = mouseRead() ;
      if(ack != ACKNOWLEDGE){
        /* resend, flag error, etc */
        log(KLOG_DEBUG,0,"Mouse did not acknowledge set sample rate command") ;
        return FAIL ;
      }
      log(KLOG_DEBUG,0,"Sending mouse sample rate value %i",value) ;
      mouseWrite(value) ;
      ack = mouseRead() ;
      if(ack != ACKNOWLEDGE){
        /* resend, flag error, etc */
        log(KLOG_DEBUG,0,"Mouse did not acknowledge sample rate %d",value) ;
        return FAIL ;
      }
      return KDSE_OK ;
}

static kStatus _getId(int* id)
{
    byte ack ;
    log(KLOG_DEBUG,0,"Sending mouse get idcommand") ;
    mouseWrite(GET_ID) ;
    ack = mouseRead() ;
    if(ack != ACKNOWLEDGE){
        /* resend, flag error, etc */
        log(KLOG_DEBUG,0,"Mouse did not acknowledge get id command") ;
        return FAIL ;
    }
    *id=mouseRead() ;
    log(KLOG_DEBUG,0,"Mouse sent ID %2x",&id) ;
    return SUCCESS ;
}


server "dev.input" {
  implements pointing {
    method listen(ps2mouseDevice *dev, message m){
      enter(DBIO,"ps2mouse::listen");
      dev->port = m->port;
      sign("ps2mouse will forward events on port %i\n",dev->port);
      return intleave(KDSE_OK);
    }
    method setSampleRate(ps2mouseDevice *dev, message m){
      enter(DBIO,"ps2mouse::setSampleRate") ;
      if(!_setSampleRate(m->value)){
	return intleave(FAIL);
      }
      dev->rate=m->value ;
      return intleave(KDSE_OK);
    }
    method setResolution(ps2mouseDevice *dev, message m){
      byte ack ;
      enter(DBIO,"ps2mouse::setResolution") ;
      log(KLOG_DEBUG,0,"Sending mouse set resolution command") ;
      mouseWrite(SET_RESOLUTION) ;
      ack = mouseRead() ;
      if(ack != ACKNOWLEDGE){
        /* resend, flag error, etc */
        log(KLOG_DEBUG,0,"Mouse did not acknowledge set resolution command") ;
        return intleave(FAIL) ;
      }
      log(KLOG_DEBUG,0,"Sending mouse resolution value %i",m->value) ;
      mouseWrite(m->value) ;
      ack = mouseRead() ;
      if(ack != ACKNOWLEDGE){
        /* resend, flag error, etc */
        log(KLOG_DEBUG,0,"Mouse did not acknowledge resolution %d",m->value) ;
        return intleave(FAIL) ;
      }
      dev->resolution = m->value ;
      return intleave(KDSE_OK) ;
    }
    method setScalling(ps2mouseDevice *dev, message m){
      byte ack ;
      unsigned mode ;
      enter(DBIO,"ps2mouse::setScalling") ;
      log(KLOG_DEBUG,0,"Sending mouse set scalling command") ;
      /* (1 = 1:1, 2 = 2:1) anything else defaults to 1:1 */
      mode=((m->value==1)||(m->value=2))?m->value:1 ;
      mouseWrite(mode==1?SET_SCALLING_1_1:SET_SCALLING_2_1) ;
      ack = mouseRead() ;
      if(ack != ACKNOWLEDGE){
        /* resend, flag error, etc */
        log(KLOG_DEBUG,0,"Mouse did not acknowledge set scalling command") ;
        return intleave(FAIL) ;
      }
      dev->scalling = mode ;
      return intleave(KDSE_OK) ;
    }
    method enableWheel(ps2mouseDevice *dev, message m){
      enter(DBIO,"ps2mouse::enableWheel") ;
      _setSampleRate(200) ;
      _setSampleRate(100) ;
      _setSampleRate(80) ;
      _getId(&dev->id) ;
      if(dev->id==3){
        dev->hasWheel=1 ;
      }
      return intleave(KDSE_OK) ;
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

kStatus mouse_reset(ps2mouseDevice* dev)
{
  byte result ;

  log(KLOG_DEBUG,0,"Sending mouse reset command") ;
  mouseWrite(RESET) ;
  result = mouseRead() ;
  if(result != ACKNOWLEDGE) // Acknowledge
  {
    log(KLOG_DEBUG,0,"Mouse did not acknowledge reset command") ;
    return FAIL ;
  }
  result = mouseRead() ;
  if(result != SELFTEST_PASS) //self-test passed
  {
    log(KLOG_DEBUG,0,"Mouse did not pass self-test (%2x)",result) ;
    return FAIL ;
  }
  result = mouseRead() ; //mouse ID
  log(KLOG_DEBUG,0,"Mouse sent ID %2x",result) ;
  dev->id = result;
  return SUCCESS ;
}

kStatus mouse_enable()
{
  byte result ;
  byte status ;
  log(KLOG_DEBUG,0,"Enabling the auxiliary mouse device") ;
  mouseWait(1);
  outb(0x64,0xA8);

  log(KLOG_DEBUG,0,"Enabling the mouse interrupt") ;
  mouseWait(1);
  outb(0x64,0x20);
  mouseWait(0);
  status=(inb(0x60) | 2);
  log(KLOG_DEBUG,0,"Mouse status %2x",status) ;

  mouseWait(1);
  outb(0x64,0x60);
  mouseWait(1);
  outb(0x60,status);

  log(KLOG_DEBUG,0,"Sending mouse default settings command") ;
  mouseWrite(SET_DEFAULTSETTINGS);
  result=mouseRead();
  if(result != ACKNOWLEDGE) // Acknowledge
  {
    log(KLOG_DEBUG,0,"Mouse did not acknowledge default settings command") ;
    return FAIL ;
  }
  log(KLOG_DEBUG,0,"Sending mouse enable command") ;
  mouseWrite(ENABLE);
  result=mouseRead();
  if(result != ACKNOWLEDGE) // Acknowledge
  {
    log(KLOG_DEBUG,0,"Mouse did not acknowledge enable command") ;
    return FAIL ;
  }
  log(KLOG_DEBUG,0,"Mouse enabled") ;
  return SUCCESS ;
}

int _mouseHandler(int no, void *data)
{
  struct ps2mouseDevice *d=(struct ps2mouseDevice*)data;
  d->packet.raw[d->bytes++] = inb(0x60);
  /* first byte should have bit 3 sticky. If not, we're out of synch */
  if (!d->packet.data.reserved && d->bytes==1) d->bytes=0;
  if(d->bytes>=3 + d->hasWheel){
    d->bytes=0;
    if (d->port) {
      if (d->lft != d->packet.data.lft){
	kpSend2(d->port,PRESSED,uptime,d->packet.data.lft==1?M_LFT_DN:M_LFT_UP) ;
	kprintc(&(banners[1]),"%C%c",CON_GOTO(44,0),
		d->packet.data.lft==1?('0'+M_LFT_DN):'-');
	d->lft = d->packet.data.lft ;
      }
      
      if (d->rht != d->packet.data.rht){
	kpSend2(d->port,PRESSED,uptime,d->packet.data.rht==1?M_RHT_DN:M_RHT_UP) ;
	kprintc(&(banners[1]),"%C%c",CON_GOTO(45,0),
		d->packet.data.rht==1?('0'+M_RHT_DN):'-');
	d->rht = d->packet.data.rht ;
      }
      
      if (d->mid != d->packet.data.mid){
	kpSend2(d->port,PRESSED,uptime,d->packet.data.mid==1?M_MID_DN:M_MID_UP) ;
	kprintc(&(banners[1]),"%C%c",CON_GOTO(46,0),
		d->packet.data.mid==1?('0'+M_MID_DN):'-');
	d->mid = d->packet.data.mid ;
      }
      
      if((d->packet.data.xMovement>0)||(d->packet.data.yMovement>0)){
	kpSend3(d->port,MOVING,uptime,
		d->packet.data.xSign?(d->packet.data.xMovement|0xffffff00):d->packet.data.xMovement,
		d->packet.data.ySign?(d->packet.data.yMovement|0xffffff00):d->packet.data.yMovement) ;
	kprintc(&(banners[1]),"%C:(%2x,%2x):.",CON_GOTO(47,0),
		d->packet.data.xMovement,d->packet.data.yMovement);
	
      }
      
      if((d->hasWheel==1)&&(d->packet.data.zMovement>0)){
	kpSend2(d->port,SCROLLING,uptime,d->packet.data.zMovement) ;
      }
    }
  }
  return SUCCESS ;
}


kStatus attachDevice(ioDeviceNfo *dev)
{
  ps2mouseDevice *d=(void *)kalloc(KMEM_KERNEL,sizeof(ps2mouseDevice));
  kMutex interrupts;
  enter(DBIO,"ps2mouse::attachDevice");
  memset(d,0,sizeof(*d));
  d->dev=dev;
  d->bytes=0;
  d->hasWheel=0;
  d->head.id=*(unsigned*)dev->data;
  sign("adding instance for inp#%i",d->head.id);
  // anykey();
  kSysLock(&interrupts);
  mouse_reset(d) ;
  mouse_enable();
  irqSetHandler(irq(12),&mouseHandler,_mouseHandler,(void*)d,IRQ_ACTIVE|IRQ_LEVELBLOCK,IRQ_PNORMAL);
  kSysUnlock(&interrupts);
  ioAddInstance(policy_ptr, (ioDriver*) d, server_ptr);
  kprintc(&(banners[1]),"%C.:has mouse:.",CON_GOTO(42,0),d->port);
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
  /*  if (!(inpService=kdsLookup(NULL,"services.dev.input",NULL).ptr))
      {
      kprint("failed to find services.dev.input\n") ;
      return intleave(FAIL);
      }*/
  return intleave((kStatus) &driver);
}
