/*************************************************************
 ** Ne2k Driver                                             **
 **---------------------------------------------------------**
 ** Write Something Interesting...err, Mobius inspired      **
 **---------------------------------------------------------**
 ** Initial Release: Whyme_t @ 08.02.05                     **
 *************************************************************/
@plugin "client.pl","symbols.pl","driver.pl"

using "dev.net":packet as net;
using "dev.net":nic as nic ;

#include <sys/thread.h> // for kCurrentTask()

#include <eth.h>
#include <ne2k.h>
#include <pci.h>
#include <policy.h>
#include <api/ioman.sym>

ioPolicyInfo *policy_ptr;
kdsImplement *server_ptr;

kdsService *netService;

@driver eth={
  bus:"pci";
  support: "pci-vendor-10EC","pci-device-8029";
}

server "dev.net" {

   implements nic {
      method readStationAddress() {
         return KERR_IO_UNKNOWN;
      }
   }

   implements packet {
      method transmit(ne2kDevice *dev, message m){
	enter(DBIO,"ne2k::xmit");
	log(KLOG_LOG,0,"Trying to transmit a packet [%s]...\n",m->data) ;
	anykey();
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

kStatus attachDevice(ioDeviceNfo *dev)
{
  ne2kDevice *d=(void *)kalloc(KMEM_KERNEL,sizeof(ne2kDevice));
  enter(DBIO,"ne2k::attachDevice");
  d->dev=dev;
  d->pci=dev->data;
  d->head.id=d->pci->ID;
  sign("adding instance for net#%i",d->head.id);
  anykey();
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

