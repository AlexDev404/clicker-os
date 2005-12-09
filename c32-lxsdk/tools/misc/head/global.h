/******** global.h *******************************************
 **  Elements partagés par l'ensemble des modules           **
 ************************************************************/
//#define __M00N__         // uncomment if you compile for MOON

//#define _NETWORK_          // comment out this line if you need1 
                           // no network support 


#include <stdio.h>         // gestion des fichiers, E/S
#ifdef __UNIX__
#include <sys/types.h>     
#include <sys/wait.h>
#include <sys/time.h>
#endif
#include <strings.h>
#ifdef _PARALLEL_
#include <unistd.h>        // gestion des processus
#include <signal.h>        // gestion des signaux.
#endif

#ifdef _NETWORK_
#include "comm.h"
#endif
 
#include "debug.h"         // gestion des messages de mise au point
#ifdef _PARALEL_
#include "handler.h"       // gestion de l'allocation des ressources.
#endif
#include "clp.h"           // gestion de la ligne de commandes.
