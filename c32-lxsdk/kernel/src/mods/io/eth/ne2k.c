/*************************************************************
 ** Ne2k Driver                                             **
 **---------------------------------------------------------**
 ** Massivley inspired by: NE2000.pdf                       **
 **                        WritingDriversForTheDP8390.pdf   **
 **                        Mobius                           **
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

byte dontClearDMABit ;

void toNic(ne2kDevice *d, const void *packet, unsigned length, unsigned int page)
{
   const byte *data ;
   byte s ;
   int i = 0 ;
   int pad = 0 ;
   length = (length+1)&~1 ;

   if(length<64){
     pad = 64 - length ;
   }

   log(KLOG_LOG,0,"ne2k-toNic: Packet Length %i With %i Byte(s) Of Padding",length,pad) ;

   dontClearDMABit = 1 ;

   log(KLOG_LOG,0,"ne2k-toNic: Preparing For Remote Transfer") ;
   out(d->ioport + REMOTEBYTECOUNT0, ((length+pad)>>0)&0x00ff) ;
   out(d->ioport + REMOTEBYTECOUNT1, ((length+pad)>>8)&0x00ff) ;
   out(d->ioport + REMOTESTARTADDRESS0, (page>>0)&0x00ff) ;
   out(d->ioport + REMOTESTARTADDRESS1, (page>>8)&0x00ff) ;
   out(d->ioport + COMMAND, CR_STA | CR_RD1) ;
   data=packet ;
   log(KLOG_LOG,0,"ne2k-toNic: Transferring Packet Data To Nic") ;
   kprint("-------------------------------------------------\n") ;
   kprint("Packet [Length %i + %i Bytes Of Pad]\n",length,pad) ;
   kprint("-------------------------------------------------\n") ;
   kprint("|00|01|02|03|04|05|06|07|08|09|0A|0B|0C|0D|0E|0F|\n") ;
   kprint("-------------------------------------------------\n") ;
   while(length>0){
     out(d->ioport + IOPORT, *data) ;
     kprint(" %2x",*data) ;
     nanosleep(100) ;
     i++ ;
     if(i>0xF){
       i=0 ;
       kprint("\n") ;
     }
     data++ ;
     length-- ;
   }
   while(pad>0){
     out(d->ioport + IOPORT, length) ; /* will be 0 */
     kprint(" --",length) ;
     i++ ;
     if(i>0xF){
       i=0 ;
       kprint("\n") ;
     }
     pad-- ;
   }
   kprint("\n-------------------------------------------------\n",length) ;
   /* Confirm in log if ne2k-isr recieved end of remote DMA
      need to come up with a new way to detect using isr */
   log(KLOG_LOG,0,"ne2k-toNic: Waiting For Remote DMA Complete Interrupt") ;
   while (((s=inb(d->ioport + INTERRUPTSTATUS)) & 0x40) == 0)
        ;
   log(KLOG_LOG,0,"ne2k-toNic: Manual Clear Of Remote DMA Complete Bit") ;
   out(d->ioport + INTERRUPTSTATUS, 0x40);
   dontClearDMABit = 0 ;
   log(KLOG_LOG,0,"ne2k-toNic: Remote Transfer Complete") ;
}

server "dev.net" {
   implements packet {
      method transmit(ne2kDevice *dev, message m){
        byte s ;
        enter(DBIO,"ne2k::xmit");
        log(KLOG_LOG,0,"ne2k-transmit: Checking If Nic Ready For Transmit") ;
        anykey();
        while ((s=inb(dev->ioport + COMMAND)) & CR_TXP) {
          log(KLOG_LOG,0,"ne2k-transmit: Transmit in progress, waiting...") ;
        }
        log(KLOG_LOG,0,"ne2k-transmit: Nic Ready To Transmit Packet") ;
        toNic(dev, m->packet, m->length, TRANSMITBUFFER<<8) ;
        log(KLOG_LOG,0,"ne2k-transmit: Preparing To Notify Nic To Transmit") ;
        out(dev->ioport + TRANSMITPAGE, TRANSMITBUFFER) ;
        out(dev->ioport + TRANSMITBYTECOUNT0, m->length & 0x00ff) ;
        out(dev->ioport + TRANSMITBYTECOUNT1, m->length >> 8) ;
        out(dev->ioport + COMMAND, CR_STA | CR_TXP | CR_RD2) ;
        log(KLOG_LOG,0,"ne2k-transmit: Done") ;
        return intleave(KDSE_OK);
      }
      method getStationAddr(ne2kDevice *dev, message m){
        enter(DBIO,"ne2k::getStationAddr") ;
        log(KLOG_LOG,0,"ne2k-getAddr: StationAddr %2x:%2x:%2x:%2x:%2x:%2x",
                                     dev->stationAddr[0],dev->stationAddr[1],
                                     dev->stationAddr[2],dev->stationAddr[3],
                                     dev->stationAddr[4],dev->stationAddr[5]) ;
        m->addr = (byte *)dev->stationAddr ;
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
  unsigned ioport ;
  byte intStatus ;
  byte txStatus ;

  // hardcoded as problems with struct obtained from data
  ioport = 0xc100 ;

  // Get interrupt status //
  intStatus = inb(ioport + INTERRUPTSTATUS) ;

  log(KLOG_LOG,0,"ne2k-isr: Events : %s%s%s%s%s%s%s%s",
                                          intStatus&0x1?"Packet Received ":"",
					  intStatus&0x2?"Packet Transmitted ":"",
					  intStatus&0x4?"Receive Error ":"",
					  intStatus&0x8?"Transmit Error ":"",
					  intStatus&0x10?"Overwrite Warning ":"",
					  intStatus&0x20?"Counter Overflow ":"",
					  intStatus&0x40?"Remote DMA Complete ":"",
					  intStatus&0x80?"Reset Status ":"") ;

  if(intStatus&0x40){
    log(KLOG_LOG,0,"ne2k-isr: Remote DMA Completed") ;
    if(!dontClearDMABit){
      log(KLOG_LOG,0,"ne2k-isr: Clearing Remote DMA Bit") ;
      out(ioport + INTERRUPTSTATUS, 0x40) ;
    }else{
      log(KLOG_LOG,0,"ne2k-isr: Leaving Remote DMA Bit For Manual Clear") ;
    }
  }
  if(intStatus&0x1){ /* packet recv */
    log(KLOG_LOG,0,"ne2k-isr: Packet received [No Driver Support Yet!]") ;
  }
  if(intStatus&0x2){ /* packet transmitted */
    log(KLOG_LOG,0,"ne2k-isr: Packet Transmitted") ;
    out(ioport + INTERRUPTSTATUS, 0x8 | 0x2) ; /* reset ptx and txe bits */
    txStatus = inb(ioport + TRANSMITSTATUS) ;
    log(KLOG_LOG,0,"ne2k-isr: Errors : %s%s%s%s%s%s%s",
                                          txStatus&0x1?"None Detected ":"",
					  txStatus&0x4?"Transmit Collided ":"",
					  txStatus&0x8?"Transmit Aborted ":"",
					  txStatus&0x10?"Carrier Sense Lost ":"",
					  txStatus&0x20?"FIFO Underrun ":"",
					  txStatus&0x40?"CD Heardbeat ":"",
					  txStatus&0x80?"Out Of Window Collision ":"") ;
    /* possible qEmu bug?? */
    {
      byte s ;
      if((s=inb(ioport + COMMAND)) & CR_TXP){
        log(KLOG_LOG,0,"ne2k-isr: CR_TXP Still Set Even After Packet Transmitted") ;
      }
    }
  }
  out(ioport + INTERRUPTMASK, imr);
  return SUCCESS;
}

kStatus initNe2k(ne2kDevice* dev)
{
         unsigned i ;
         byte Buffer[32] ;
         byte WordLength ;

         dontClearDMABit = 0 ;

         log(KLOG_LOG,0,"ne2k-init: Reseting Card") ;
         out(dev->ioport + NE_RESET, inb(dev->ioport + NE_RESET)) ;
         while((inb(dev->ioport + INTERRUPTSTATUS)&0x80)==0)
            ;
         log(KLOG_LOG,0,"ne2k-init: Clearing All Pending Interrupts") ;
         out(dev->ioport + INTERRUPTSTATUS, 0xff) ;
         log(KLOG_LOG,0,"ne2k-init: Init Card") ;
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
         out(dev->ioport + INTERRUPTSTATUS, 0xFF);        // interrupt status register
         out(dev->ioport + INTERRUPTMASK, imr);           // interrupt mask register
         out(dev->ioport + TRANSMITCONFIGURATION, tcr);   // TCR in norma1 mode

         // NIC is now ready for reception
         log(KLOG_LOG,0,"ne2k-init: Card Init Done") ;
         log(KLOG_LOG,0,"ne2k-init: Getting Station Addr") ;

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
         log(KLOG_LOG,0,"ne2k-init: Got Station Addr") ;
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
         kprint("NE2K or Compatible network adapter found. WL=%2x\n",WordLength) ;
         kprint("%s      HWaddr %2x:%2x:%2x:%2x:%2x:%2x\n",
                                     dev->dev->pname,
                                     dev->stationAddr[0],dev->stationAddr[1],
                                     dev->stationAddr[2],dev->stationAddr[3],
                                     dev->stationAddr[4],dev->stationAddr[5]) ;
         kprint("          Interrupt:%2x Base address:0x%4x\n",dev->pci->irqLine, dev->ioport) ;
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

