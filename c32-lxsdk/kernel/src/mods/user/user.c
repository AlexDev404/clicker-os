/*****************************************************************
 ** This modules adds the user-level support to the microkernel **
 **-------------------------------------------------------------**
 ** UserLevel is provided by the way of a program loader for the**
 ** default program class and a set of memory objects to support**
 ** it.                                                         **
 ** This module is actually the 'native Clicker Execution Env.  **
 **-------------------------------------------------------------**
 ** Initial release: 18.08.01 - second reality                  **
 ** Last Changes : 15.02.05 -- adding KDS sysresources          **
 *****************************************************************/

@plugin "client.pl"
using "sys.binterpreter":program as prog;

#include <sys/interrpt.h>
#include <sys/process.h>
#include <syscall.h>
#include "noexport.h"
/* are those really needed ? 
typedef enum syscodes{
  SC_PROC_EXIT,SC_PROC_OPEN,SC_PROC_CLOSE,SC_PROC_FORK,SC_PROC_THREAD,
  SC_PROC_EXEC,SC_PROC_GETPID
} syscodes;
*/
kStatus init()
{
  kStatus ok=FAIL;

  enter(DBINIT,"userlevel::init");
  ok=progDoInit() && binDoInit();

  return intleave(ok);

}
