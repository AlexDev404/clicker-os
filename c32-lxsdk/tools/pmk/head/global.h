/******** global.h *******************************************
 **  Elements partagés par l'ensemble des modules           **
 ************************************************************/
#ifndef __GLOBAL_H
#define __GLOBAL_H
#define __DEBUG__
//#define __VERBOSE__
#define __TOOLS__
#define __COFF_NEED_RELOCS__

#include <stdio.h>         // gestion des fichiers, E/S
#include <strings.h>
#include "debug.h"         // gestion des messages de mise au point
#include "clp.h"           // gestion de la ligne de commandes.

#define MAX_WORKERS 5

//! structure contenant les paramètres d'initialisation interprétés
struct appParams {
  clpSet *options;
  int base;
  int work; //!< size of workspace
  int access; //!< size of the address space for user space.
  char *inName;
  FILE *inFile;
  char *outName;
  FILE *outFile;
  char *entry;
  unsigned long target;  //!< adresse de relogement souhaitée
  int errors;
  int linked;
  unsigned nworkers; //!< how many worker threads defined ?
  char* worker[MAX_WORKERS]; //!< symbol entry point for workers.
};

extern struct appParams App;
//typedef unsigned short int ushort;
//typedef unsigned long ulong;
//typedef unsigned char byte;

// needed to include kernel definitions.
//typedef unsigned int dword;
//typedef unsigned short int word;
//typedef unsigned char byte;
//typedef unsigned long ulong;
//typedef unsigned short ushort;
#define __NO_STD_TYPES__  
#include <sys/ktypes.h>

#endif
