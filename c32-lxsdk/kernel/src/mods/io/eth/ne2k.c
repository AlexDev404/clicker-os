/*************************************************************
 ** Ne2k Driver                                             **
 **---------------------------------------------------------**
 ** Massivley inspired by WritingDriversForTheDP8390.pdf    **
 ** && Mobius                                               **
 **---------------------------------------------------------**
 ** Initial Release: Whyme_t @ 08.02.05                     **
 *************************************************************/
@plugin "client.pl","symbols.pl","driver.pl"

using "dev.net":packet as net;

#include <sys/thread.h> // for kCurrentTask()

#include <eth.h>
#include <ne2k.h>
#include <pci.h>
#include <policy.h>
#include <sys/interrpt.h>
#include <sys/display.h>
#include <sys/io.h>
#include <api/ioman.sym>
#include <api/pcicore.sym>

#define out(A,B) outb(B,A)

ioPolicyInfo *policy_ptr;
kdsImplement *server_ptr;

ioOwner ione2kModule;

irqHandler ne2kHandler={pname:"Ne2k"};

kdsService *netService;

@driver {
  bus: "pci";
  support: "pci-vendor-10EC","pci-device-8029";
  provide: "net";
}

server "dev.net" {
   implements packet {
      method transmit(ne2kDevice *dev, message m){
        enter(DBIO,"ne2k::xmit");
        log(KLOG_LOG,0,"Trying to transmit a packet...\n") ;
        anykey();
        return intleave(KDSE_OK);
      }
      method getStationAddr(ne2kDevice *dev, message m){
        enter(DBIO,"ne2k::getStationAddr") ;
        log(KLOG_LOG,0,"StationAddr %2x:%2x:%2x:%2x:%2x:%2x\n",
                                     dev->stationAddr[0],dev->stationAddr[1],
                                     dev->stationAddr[2],dev->stationAddr[3],
                                     dev->stationAddr[4],dev->stationAddr[5]) ;
        return intleave(KDSE_OK);
      }
      method receive(){
        return KERR_IO_UNKNOWN;
      }
   }

   on wakeup(kdsImplement *imp, ioPolicyInfo *pol){
     enter(DBIO,"ne2k::wakeup");
     policy_ptr=pol;
     server_ptr=imp;
     sign("policy_ptr %x server_ptr %x\n", &pol, &imp) ;
     anykey();
     leave();
   }
}

int _ne2kHandler(int no, void *data)
{
  struct ne2kDevice *dev=(struct ne2kDevice*)data ;
  byte isr ;
  kprint("\n********** Ne2K ISR **********\n") ;
  isr = inb(dev->ioport + INTERRUPTSTATUS) ;
  kprint("ne2k: interruptstatus reg %2x\n",isr) ;
  kprint("********** Ne2K ISR **********\n") ;
  return SUCCESS;
}

kStatus initNe2k(ne2kDevice* dev)
{
         unsigned i ;
         byte Buffer[32] ;
         byte WordLength ;
         kprint("Ne2k init...") ;
         out(dev->ioport + COMMAND, 0x21);                // stop mode
         out(dev->ioport + DATACONFIGURATION, dcr);       // data configuration register
         out(dev->ioport + REMOTEBYTECOUNT0, 0);          // low remote byte count
         out(dev->ioport + REMOTEBYTECOUNT1, 0);          // high remote byte count
         out(dev->ioport + RECEIVECONFIGURATION, rcr);    // receive configuration register
         out(dev->ioport + TRANSMITPAGE, 0x20);           // transmit page start
         out(dev->ioport + TRANSMITCONFIGURATION, 2);     // temporarily go into Loopback mode
         out(dev->ioport + PAGESTART, 0x26);              // page start
         out(dev->ioport + BOUNDARY, 0x26);               // boundary register
         out(dev->ioport + PAGESTOP, 0x40);               // page stop
         out(dev->ioport + COMMAND, 0x61);                // go to page 1 registers
         out(dev->ioport + CURRENT, 0x26);                // current page register
         out(dev->ioport + COMMAND, CR_STA | CR_RD2);     // back to page 0, start mode
         out(dev->ioport + INTERRUPTSTATUS, 0xff);        // interrupt status register
         out(dev->ioport + INTERRUPTMASK, imr);           // interrupt mask register
         out(dev->ioport + TRANSMITCONFIGURATION, tcr);   // TCR in norma1 mode
         // NIC is now ready for reception
         kprint("done!\nGetting Station Addr...") ;
         // read station address
         out(dev->ioport + REMOTEBYTECOUNT0, 0x20) ;
         out(dev->ioport + REMOTEBYTECOUNT1, 0x00) ;
         out(dev->ioport + REMOTESTARTADDRESS0, 0x00) ;
         out(dev->ioport + REMOTESTARTADDRESS1, 0x00) ;
         out(dev->ioport + COMMAND, CR_STA | CR_RD0 | CR_PAGE0) ;

         WordLength=2 ;
         for(i=0; i<32; i+=2){
           Buffer[i] = inb(dev->ioport + IOPORT) ;
           Buffer[i+1] = inb(dev->ioport + IOPORT) ;
           if(Buffer[i] != Buffer[i+1])
             WordLength=1;
         }
         kprint("done!\n") ;
         if(WordLength==2){
           for(i=0; i<6; i++){
             dev->stationAddr[i] = Buffer[i*2] ;
           }
           out(dev->ioport + DATACONFIGURATION, dcr) ;
         }else{
           for(i=0; i<6; i++){
             dev->stationAddr[i] = Buffer[i] ;
           }
         }
         kprint("\nNE2K or Compatible network adapter found. WL=%2x\n",WordLength) ;
         kprint("\n%s      HWaddr %2x:%2x:%2x:%2x:%2x:%2x\n",
                                     dev->dev->pname,
                                     dev->stationAddr[0],dev->stationAddr[1],
                                     dev->stationAddr[2],dev->stationAddr[3],
                                     dev->stationAddr[4],dev->stationAddr[5]) ;
         kprint("          Interrupt:%2x Base address:0x%4x\n\n",dev->pci->irqLine, dev->ioport) ;
         return KDSE_OK;
}

kStatus attachDevice(ioDeviceNfo *dev)
{
  ne2kDevice *d=(void *)kalloc(KMEM_KERNEL,sizeof(ne2kDevice));
  enter(DBIO,"ne2k::attachDevice");
  d->dev=dev;
  d->pci=dev->data;
  d->head.id=d->pci->ID;
  sign("adding instance for net#%i",d->head.id);
  anykey();
  makePciResource(&d->pci->pci_id,PCICFG_BASEADDR0,&(d->baseAddr),ione2kModule) ;
  d->ioport = d->baseAddr.req.ports.lo ;
  sign("using ioport %x\n",d->ioport) ;
  irqSetHandler(irq(d->pci->irqLine),&ne2kHandler,_ne2kHandler,(void*)(&d),IRQ_ACTIVE | IRQ_LEVELBLOCK,IRQ_PNORMAL);
  initNe2k(d) ;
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
  enter(DBIO,"NE2k::init");
  anykey();
  if (!(netService=kdsLookup(NULL,"services.dev.net",NULL).ptr))
  {
    kprint("failed to find services.dev.net\n") ;
    return intleave(FAIL);
  }
  return intleave((kStatus) &driver);
}

