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
symbols group("system.io")
 objexp("port.PIT")
     ioResource PIT=IO_PORTS_DEF(0x40,0x4f,&ioBasicsModule);
  end
end

kStatus init()
{
  return kdsRegister(NULL,"system.io.port.PIT",KOBJ(&PIT));
}

