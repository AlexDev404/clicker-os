/****************************************************************
 ** Bios Data Area scanner                                     **
 **------------------------------------------------------------**
 ** This tool will act as a busscanner for legacy devices that **
 ** are mentionned in Bios Data Area                           **
 **------------------------------------------------------------**
 ** Initial release: pype, 02.03.05                            **
 ****************************************************************/

@plugin "client.pl","driver.pl"

client "sys.iobroker":manager as io;

#include <sys/io.h>
#include <sys/naming.h>

@driver legacy={
  bus:     "bus";
  request: "BOOTLOAD" (0x10);
  provide: "bdascan";
};

ioBusNfo *ps2;
struct BiosDataArea {
  word serial_base[4];
  word parallel_base[3];
  word EBDA_segment;
  word hardware;
  byte post_status;
  byte memory[2];
  byte reserved[2];
  byte keyboard[7+32];
  byte floppy[10];
  byte videomode;
  word videowidth;
  word videopage;
  word videoalt[28];
  dword midnight;
  byte misc[5];
  byte hddisks;
};
  
  
  

kStatus init() 
{
  struct BiosDataArea *bda=a2l(0x400);
  ps2=ioCreateBus("ps2");
  
  if (bda->hardware&4) kprint("[BIOS] PS/2 pointing device avl.\n");
  kprint("[BIOS] %i floppy disk units\n",1+((bda->hardware>>6)&3));
  kprint("[BIOS] %i serial comm units\n",(bda->hardware>>9)&7);
  kprint("[BIOS] %i parallel    units\n",(bda->hardware>>14)&3);
  kprint("[BIOS] %i fixed  disk units\n",bda->hddisks);
  return SUCCESS;
}
