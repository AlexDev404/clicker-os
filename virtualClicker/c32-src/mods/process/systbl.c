#include <sys/global.h>
#include <sys/process.h>
#include <sys/resource.h>


int _exitCall(kProcess *proc, kresParams

/*! \addtogroup modprocess
 * @{
 */


kresClass processResourceClass={
  "process",6,NULL,NULL,{
    _exitCall, //!< end a process
    _openCall, //!< create a resource handle
    _closeCall,//!< remove a resource handle
    _forkCall, //!< duplicate this process
    _threadCall,//!< create a new thread in this process
    _execCall, //!< starts another program in a new process
  }
};

	      /*! @} */
