/********* debug.h ** MODULE: DEBUG *******************************************
 ** BUT: Permettre l'affichage de messages de mise au point sous certaines   **
 **      condition (par exemple, en filtrant les messages selont leur source **
 **--------------------------------------------------------------------------**
 ** Initial Release: PYPE - a long time ago                                  **
 ** Last Change    : --nope--                                                **
 ** Last Debug     : --nope--                                                **
 *****************************************************************************/


//====== PARAMETRES ==========================================================
// DebugMaxDepth: nombre maximal de routines imbriquées où les messages de
//    mise au point peuvent être émis.
#define DEBUGMAXDEPTH 32      

// DebugMasks : sources de messages possibles. un bit est assigné à chaque
//    source. Une source peut correspondre à un ensemble de bits.
enum debugmasks 
{ DBMAIN=1,DBSUB=2,DBFILE=4,DBMISC=8,DBHND=16,DBCOMM=32};

//====== VARIABLES ===========================================================
extern int DbMsk;    /* masque de reception des erreurs */
extern int DbLvl;    /* niveau maximal de debug souhaite */
extern int DbPid;    /* 1 pour forcer l'affichage du PID */
extern FILE *stdebug;
//====== METHODES ============================================================
void enter(int mask, char *name);
void leave();
void dump_file(FILE *desc,int pos);
void dump_array(int nb,void *pos,char type);
void sign(char *s,...);
void anykey(void);
