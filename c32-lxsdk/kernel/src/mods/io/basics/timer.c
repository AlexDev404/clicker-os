/* -- slang -- */
/********************************************************
 ** Input/Output subsystem ... 
 ** Timing management.
 **----------------------------------------------------**
 ** Initial release : Pype - 10.02.03                  **
 *******************************************************/

#include <sys/global.h>

#define __TIMING_WAKEUP_PREFIX(x) ti##x
#define __TIMING_CLOCK_PREFIX(x) ti##x
#include <api/kernel.api>
#include <api/iobasics.api>
#include <slang.h>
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

server("iobasics","sys.timer")
implements("wakeup")
method("setAfter") _setafter(void *nul, register struct ti_setAfter_msg* m) 
{
  return KDSE_NOIMP;
}

method("setAt") _setat(void *nul, register struct ti_setAt_msg* m)
{
  return KDSE_NOIMP;
}
