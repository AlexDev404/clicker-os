/*************************************************************
 ** Ne2k Driver                                             **
 **---------------------------------------------------------**
 ** Write Something Interesting...err, Mobius inspired      **
 **---------------------------------------------------------**
 ** Initial Release: Whyme_t @ 08.02.05                     **
 *************************************************************/
@plugin "client.pl","symbols.pl"
using "dev.net":packet as net;
using "dev.net":nic as nic ;

#include <eth.h>
#include <ne2k.h>
#include <pci.h>
#include <policy.h>
#include <api/ioman.sym>

ioPolicyInfo *policy_ptr;
kdsImplement *server_ptr;

kdsService *netService;

server "dev.net" {

   implements nic {
      method readStationAddress() {
         return KERR_IO_UNKNOWN;
      }
   }

   implements packet {
      method transmit(ne2kDevice *dev, message m){
         kprint("Trying to transmit a packet [%s]...\n",m->data) ;
         return KDSE_OK;
      }
      method receive(){
         return KERR_IO_UNKNOWN;
      }
   }

   on wakeup(kdsImplement *imp, ioPolicyInfo *pol){
      policy_ptr=pol;
      server_ptr=imp;
      kprint("policy_ptr %x server_ptr %x\n", &pol, &imp) ;
   }
}

kStatus attachDevice(ioDeviceNfo *dev)
{
  ne2kDevice *d=(void *)kalloc(KMEM_KERNEL,sizeof(ne2kDevice));
  d->dev=dev ;
  ioAddInstance(policy_ptr, (ioDriver*) d, server_ptr);
  return SUCCESS;
}

ioDriverControl driver={
  attachDevice,
  NULL,
  NULL
};

kStatus init()
{
  if (!(netService=kdsLookup(NULL,"services.dev.net",NULL).ptr))
  {
    kprint("failed to find services.dev.net\n") ;
    return FAIL;
  }
  return (kStatus) &driver;
}

