/* -- slang -- */
/********************************************************
 ** Input/Output subsystem ... 
 ** Timing management.
 **----------------------------------------------------**
 ** Initial release : Pype - 10.02.03                  **
 *******************************************************/

#include <sys/global.h>
#include <api/kernel.api>
#include <sys/io.h>
#include <sys/naming.h>

ioOwner ioBasicsModule;

ioResource PIT={
  clss:IO_PORTS, 
  owner:&ioBasicsModule,
  req: {ports: {lo: 0x40, hi: 0x4f}}
};

kStatus init()
{
  return kdsRegister(NULL,"system.io.ports.PIT",KOBJ(&PIT));
}
