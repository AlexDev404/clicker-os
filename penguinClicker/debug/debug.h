/********* debug.h ** MODULE: DEBUG *******************************************
 ** BUT: Permettre l'affichage de messages de mise au point sous certaines   **
 **      condition (par exemple, en filtrant les messages selont leur source **
 **--------------------------------------------------------------------------**
 ** Initial Release: PYPE - a long time ago                                  **
 ** Last Change    : no change                                               **
 ** Last Debug     : --nope--                                                **
 *****************************************************************************/
#ifdef __DEBUG_C__
#define __DEBUG__
#endif

//====== PARAMETRES ==========================================================
// DebugMaxDepth: nombre maximal de routines imbriquées où les messages de
//    mise au point peuvent être émis.
#define DEBUGMAXDEPTH 32      
#define DEBUGMAXFIELDS 16

// DebugMasks : sources de messages possibles. un bit est assigné à chaque
//    source. Une source peut correspondre à un ensemble de bits.
enum debugmasks 
{ DBMAIN=1,DBSUB=2,DBFILE=4,DBMISC=8,DBLEX=16,DBCTX=32,
  DBSTORE=64,DBHTML=128};

//====== VARIABLES ===========================================================
extern int DbMsk;    /* masque de reception des erreurs */
extern int DbLvl;    /* niveau maximal de debug souhaite */
extern int DbPid;    /* 1 pour forcer l'affichage du PID */
extern FILE *stdebug;
extern FILE *stdbin;

typedef struct debugField {
  char *name;
  char code;       // debug code that identifies the 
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

