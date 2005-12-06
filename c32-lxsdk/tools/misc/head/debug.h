/********* debug.h ** MODULE: DEBUG *******************************************
 ** GOAL: conditionnal display of debugging messages, e.g. based on categories*
 **    or depth                                                              **
 **--------------------------------------------------------------------------**
 ** Initial Release: PYPE - a long time ago                                  **
 ** Last Change    : --nope--                                                **
 ** Last Debug     : --nope--                                                **
 *****************************************************************************/


//====== PARAMETRES ==========================================================
// DebugMaxDepth: maximum depth of nested functions that can display debug
// messages
#define DEBUGMAXDEPTH 32      

// DebugMasks : available message sources. Each 'source' corresponds to a 
//  bit in the mask and each function can use a subset of all sources.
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
