/********* debug.h ** MODULE: DEBUG *******************************************
 ** BUT: Permettre l'affichage de messages de mise au point sous certaines   **
 **      condition (par exemple, en filtrant les messages selont leur source **
 **--------------------------------------------------------------------------**
 ** Initial Release: PYPE - a long time ago                                  **
 ** Last Change    : --nope--                                                **
 ** Last Debug     : --nope--                                                **
 *****************************************************************************/
#ifdef __DEBUG_C__
#define __DEBUG__
#endif

//====== PARAMETRES ==========================================================
// DebugMaxDepth: nombre maximal de routines imbriqu‚es o— les messages de
//    mise au point peuvent ˆtre ‚mis.
#define DEBUGMAXDEPTH 32      
#define MAXDEBUGFIELDS 16

// DebugMasks : sources de messages possibles. un bit est assign‚ … chaque
//    source. Une source peut correspondre … un ensemble de bits.
enum debugmasks 
{ DBMAIN=1,DBSUB=2,DBFILE=4,DBMISC=8,DBLEX=16,DBCTX=32,
  DBSTORE=64,DBSR=128,DBINP=256,DBWALK=512};

//====== VARIABLES ===========================================================
extern int DbMsk;    /* masque de reception des erreurs */
extern int DbLvl;    /* niveau maximal de debug souhaite */
extern int DbPid;    /* 1 pour forcer l'affichage du PID */
extern FILE *stdebug;

typedef struct debugField {
  char *name;
  char code;       // debug code that identifies the 
  void *offset;    // field offset in the structure
  void *extra[2];  // some extra features.
} debugField;

typedef struct debugRecord {
  char *name;
  int nb;
  debugField fields[MAXDEBUGFIELDS];
} debugRecord;



//====== METHODES ============================================================
// WARNING! Because debug functions may be mapped to void macros, you MUST NOT
// use side-effects in their arguments !!

#ifdef __DEBUG__
void enter(int mask, char *name);
void leave();
void dump_file(FILE *desc,int pos);
void dump_array(int nb,void *pos,char type);
void sign(char *s,...);
void anykey(void);
#else            // (neither __DEBUG__ nor __DEBUG_C__)
#define enter(m,n) 
#define leave() 
#define sign(s...) 
#define anykey() 
#endif

#ifdef __DEBUG_MEM__
#define palloc(x,y) ({\
enter(DBMISC,"calloc");\
sign("calloc(0x%x,0x%x)\n",x,y);\
intleave(calloc(x,y));\
})
#else 
#define palloc calloc
#endif
  
