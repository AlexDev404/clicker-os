/******* debug.h ** MODULE: DEBUG *******************************************
 ** BUT: Permettre l'affichage de messages de mise au point sous certaines **
 **    condition (par exemple, en filtrant les messages selont leur source **
 **------------------------------------------------------------------------**
 ** Initial Release: PYPE - a long time ago                                **
 ** Last Change    : PYPE - 13-9-00 : __TRACE__ mode added                 **
 ** Pype - 15.6.1  : added FAIL_RETURN to simplify exit hooks              **
 ** Last Debug     : --nope--                                              **
 ***************************************************************************/
#ifndef __DEBUG_H
#define __DEBUG_H

#ifdef __DEBUG_C
#define __DEBUG__
#endif

//====== PARAMETRES ========================================================
// DebugMaxDepth: maximal amount of nested routines where debug messages 
//    can bee seen
#define DEBUGMAXDEPTH 32      
#define DEBUGMAXFIELDS 16

// DebugMasks : all possible messages sources. One bit is given to each.
//    You can combine them to fit your functions' requirements
enum debugmasks 
{ 
  DBMAIN=1,   // main process (init...)
  DBINIT=1,
  DBSUB=2,    // sub-processes
  DBFILE=4,   // anything doing with files or IO
  DBMISC=8,   // a secondary function of another class
  DBINT=16,   // interrupt management
  DBMEM=32,   // memory management
  DBKDS=64,   // the kernelDynamics 
  DBSTORE=128,// storage (mostly in koLib)
  DBPROC=256, // process management
  DBNFO=512,  // info shower system
  DBPAGING=1024, // paging system.
  DBSCALL=2048, // system call
  DBSYNC=4096, // process synchronisation
  DBALLOC=8192, // resource allocation (mem, etc.)
  DBEVENT=16384, //!< event processing.
  DBIO=32768, //!< input/output subsystem.
};

#define DEBUG_NBCLASSES 16

//====== VARIABLES ===========================================================
#ifndef __MODULE__
extern int DbMsk;    //!< maks for displayable signs.eurs 
extern int DbLvl;    //!< debug depth wished
extern int DbPid;    //!< thread currently having the debug display
extern int DbTop;    //!< actual debug depth
extern int DbStk[];  //!< masks stack
extern char *DbNam[];//!< function names stack
extern int skiplevel;
#else
#ifndef __MODULE_HELPER__
extern int *DbMsk;
extern int *DbLvl;
extern int *DbTop;
extern int *DbStk;
extern char **DbNam;
#endif
#endif
#ifdef __ENHANCED_DEBUG__
typedef struct debugField {
  char *name;
  char code;       //!< debug code that identifies the 
  int offset;    // field offset in the structure
  void *extra[2];  // some extra features.
} debugField;

typedef struct debugRecord {
  char *name;
  int nb;
  debugField fields[DEBUGMAXFIELDS];
} debugRecord;


// Une énumération est définie par un ensemble de couple (valeur, nom).
// Ces couples sont simplements rassemblés dans un tableau terminé par un
// couple du type (x,NULL).
typedef struct debugEnum {
  int value;
  char *name;
} debugEnum;
#endif



//====== METHODES ============================================================
// WARNING! Because debug functions may be mapped to void macros, you MUST NOT
// use side-effects in their arguments !!

#ifdef __DEBUG__
#ifndef __MODULE__
void enter(int mask, char *name);
void leave();
void dump_array(int nb,void *pos,char type);
void sign(char *s,...);
void anykey(void);
int  intleave(int r);
#endif // module_helper

#else            // (neither __DEBUG__ nor __DEBUG_C__)
#undef enter(m,n)
#undef leave()
#undef intleave(x)
#undef sign(s...)
#undef anykey()
#ifdef __TRACE__
#define enter(m,n) {DbTop++; if (DbTop<DbLvl) {DbNam[DbTop]=n;DbStk[DbTop]=m;}}
#define leave()     DbTop--;
#define intleave(x) ({DbTop--; x;})
#define sign(s...)
#define anykey()
#else
#define enter(m,n)
#define leave()
#define sign(s...)
#define anykey()
#define intleave(x) (x)
#endif // trace
#endif // debug


#define xleave(x) (__typeof__(x))intleave((int)x)
#define fail(fmt, args...) {sign(fmt, ## args); __FAIL_RETURN (__FAIL_LEAVE(__FAIL));}
#define __FAIL_RETURN(x) return x
#define __FAIL_DEFAULT(x) intleave(x)
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)
#ifndef __MODULE__
void fatal(char *cause);
void error(char *cause);
#endif
#endif // debug.h
