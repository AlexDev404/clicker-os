/*********************************************************
 ** The CreateProcess KEXT handler                      **
 ** --- THIS CODE IS NOT IN USE SO FAR ---              **
 **-----------------------------------------------------**
 ** This component allows the 'process' module to hook  **
 ** some modules so that they can be loaded in a freshly**
 ** preparated address space. This is required for pro- **
 ** -cesses like Environment Execution bootstrappers.   **
 **-----------------------------------------------------**
 ** Initial release : pype@01.09.04                     **
 *********************************************************/

#include <api/kernel.api>
#include <sys/global.h>
#include <sys/kds.h>

#include <slang.h>

struct kextProcess {
  vaddr_t poolbase;
  vaddr_t poollimit;
  char envname[0];
};

//! kds://system.environments.*
/*! the place where process created for EE bootstrap are
 *  registered.
 */
kdsNamer *environments;

kStatus pkInit() {
  environments=(kdsNamer*)kdsRegister(NULL,"system.environments",KMKSET(0,0));
  return (environments!=NULL);
}



group("services-var.sys.kds.kext")
     export("NENV")

     //! create a new environment and continue loading the module there.
     
kStatus procKext(struct kmodExtension* kext,
		 kdefModule* def, kdsModule* mod
{
  
  struct kextProcess *kp=(kextProcess*)(kext+1);

  enter(DBKDS|DBPROC,"process::createProcKEXT");
  
  

  
  return intleave(SUCCESS);
}

end
end

