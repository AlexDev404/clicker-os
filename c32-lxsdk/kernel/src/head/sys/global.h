/******************************************************************
 ** This is the global include file, defining what everyfile need**
 **--------------------------------------------------------------**
 ** Initial Release 25/8/00 (Pype)                               **
 ** Last Debug      -nope-                                       **
 ** Last Change     -nope-                                       **
 ******************************************************************/

#ifndef __GLOBAL_H
#define __GLOBAL_H

#ifndef __GCC3__
#define AUTOSIZE 0
#else
#define AUTOSIZE
#endif

#define DEFAULT_SHORT_ENUMS 1
//#define __PARANOIA__
//#define __NO_DEBUG__
// compilation choices
//! turns on the realtime-debug system
#ifndef __NO_DEBUG__
#define __DEBUG__
#endif

//! display enhancement inside kernel
#define __DSP_ENHANCED__

//! tests enabled.

#define __TEST_COMPONENTS__

//! info system enabled.
#define __INFO_COMPONENTS__

/* ===================================================================
    consants and architecture-dependent defines
   =================================================================*/
#define NULL (void*)0L
#define __IA32__
#define __CLICKER__
#define __FLAT_STACK__
#define size_t int

/* ===================================================================
     machine types (assumes an INT is a 32bits value).
   ===================================================================*/
typedef unsigned int dword;
typedef unsigned short int word;
typedef unsigned char byte;
typedef unsigned long ulong;
typedef unsigned short ushort;

#include <sys/memops.h>
#include <sys/ktypes.h>
#include <sys/debug.h>
#include <sys/error.h>

#define __VIRTUAL_SETS__
#endif /* GLOBAL_H */
