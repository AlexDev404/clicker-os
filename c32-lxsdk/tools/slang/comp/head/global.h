// flags g‚n‚raux pour l'environnement PPP

//#define __VERBOSE__
#ifndef __LOCAL_NO_DEBUG__
#define __DEBUG__
//#define __DEBUG_MEM__
//#define __PARANOIA__
#endif

// fichiers g‚n‚raux
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include "debug.h"
#include "clp.h"
#include "avl.h"

// types g‚n‚raux pour l'environnement PPP
#ifdef BOOLEAN
typedef enum bool {false=0;true};
#endif
#ifndef _SYS_TYPES_H
typedef unsigned short ushort;
#endif

// fichiers d'en-tˆte particuliers:
#define CHUNKSIZE 512
#include "data.h"      // informations construites depuis BUILDSR
#include "context.h"
#include "nodes.h"      
#include "stack.h"     // pile de compilation. N‚cessite node. 
#include "t2html.h"