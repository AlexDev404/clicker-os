/******** global.h *******************************************
 **  shared components           **
 ************************************************************/
//#define __M00N__         // uncomment if you compile for MOON

//#define _NETWORK_          // comment out this line if you need1 
                           // no network support 


#include <stdio.h>         
#ifdef __UNIX__
#include <sys/types.h>     
#include <sys/wait.h>
#include <sys/time.h>
#endif
#include <strings.h>
#ifdef _PARALLEL_
#include <unistd.h>        
#include <signal.h>        
#endif

#ifdef _NETWORK_
#include "comm.h"
#endif
 
#include "debug.h"         
#ifdef _PARALEL_
#include "handler.h"       
#endif
#include "clp.h"           
