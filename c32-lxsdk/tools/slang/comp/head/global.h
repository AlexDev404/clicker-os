// Generic flags and info for PPP dev environment

//#define __VERBOSE__
#ifndef __LOCAL_NO_DEBUG__
#define __DEBUG__
//#define __DEBUG_MEM__
//#define __PARANOIA__
#endif

#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include "debug.h"
#include "clp.h"
#include "avl.h"

#ifdef BOOLEAN
typedef enum bool {false=0;true};
#endif
#ifndef _SYS_TYPES_H
typedef unsigned short ushort;
#endif

#define CHUNKSIZE 512
#include "data.h"      // informations construites depuis BUILDSR
#include "context.h"
#include "nodes.h"      
#include "stack.h"     
#include "t2html.h"
