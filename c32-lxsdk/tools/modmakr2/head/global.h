/******** global.h *******************************************
 **  Elements partagés par l'ensemble des modules           **
 ************************************************************/
#define __DEBUG__
#ifndef __GLOBAL__
#define __GLOBAL__
//#define __VERBOSE__

#include <stdio.h>         // gestion des fichiers, E/S
#include <stdlib.h>
#include <strings.h>
#include "debug.h"         // gestion des messages de mise au point
#include "clp.h"           // gestion de la ligne de commandes.

typedef enum kStatus {
  OFF, ON, FAIL=OFF, SUCCESS=ON
} kStatus;

/** -- this belongs to <file/kmod.h>
typedef enum modType {
  MOD_INVALID,
  MOD_KERNAL,
  MOD_SYSTEM,
  MOD_INTERMEDIATE,
  MOD_ENDLEVEL,
} modType;
*/

struct Xheader {
  char *tag;
  char *file;
  int size;
};

#define MAX_XHEADERS 32

//! parsed command line parameters.
struct appParams {
  clpSet *options; //!< the description of allowed input options.
  char *inName;    //!< name of the input file
  FILE *inFile;    //!< resolved input file
  char *outName;   //!< name of the output file
  FILE *outFile;   //!< resolved output name
  char *name;      //! name of the produced module
  unsigned long target;  //!< wished relocation address
  int type;    //!< requested module type. this is an enum modType
  kStatus autoImported; //!< auto-import feature status.
  kStatus dosSymbols; //!< do symbols have a leading underscore ?
  int errors;      //!< errors counter.
  int xheaders_cnt;
  struct Xheader xheaders[MAX_XHEADERS];
  int xheaders_size;
};

extern struct appParams App;
#ifndef _SYS_TYPES_H
typedef unsigned short int ushort;
typedef unsigned long ulong;
#endif
typedef unsigned char byte;


#endif
