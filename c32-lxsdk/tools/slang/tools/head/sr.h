/***** SR table Builder ************************************** sr.h ***
 ** constantes, types et variables partagées.                        **
 *********************************************************************/

//====> CONSTANTES <=================================================
#define IDMAXLEN 32            // taille maximale d'un identificateur de classe ou d'un symbole terminal.
#define SYNCLASSMAX 256        // nombre maximal de règles syntaxiques
#define TERMSYMMAX  256        // nombre maximal de symboles terminaux
#define RULEMAXLEN  16         // taille maximale d'une règles de production
#define SYNRULEMAX 16          // nombre maximal de règles de production pour une classe.
#define CLASS 0
#define SYMBOL SYNCLASSMAX       
#define VOID 0+CLASS           // description de la classe vide
#define SBAR 0+SYMBOL          // description du symbole $
#define DISTING 1              // description de la variable distinguée

//=====> Structures des composants des ensembles dynamiques <========== 
// Structure d'une règle de production
typedef struct synrule {
  struct synrule *next;        // règle de production suivante
  ushort lenght;              // longueur de la règle
  ushort tokens[RULEMAXLEN];   // composants.
} synrule;

// Structure d'un composant de la SHIFT LIST ou de la REDUCE LIST.
typedef struct shnode {
  struct shnode *next;         // composant suivant
  ushort stk;                  // lexème sur le stack
  ushort inp;                  // lexème sur l'input
} shnode;        


typedef enum srstatus{NOPE=0,SHIFT=1,REDUCE=2,BUG=3} srStatus;


extern FILE *grammar;   // fichier d'entrée: description de la grammaire.
extern FILE *srout;     // fichier de sortie: table sr.
extern FILE *scout;     // fichier de sortie: classes syntaxiques.
extern FILE *tsout;     // fichier de sortie: symboles terminaux.

//=====> CONSERVATION DES INFORMATIONS SUR LA GRAMMAIRE <===========
#ifndef __SRTBUILD_C__
extern int NbClass,NbSymbol;
extern char *SynClass[SYNCLASSMAX];         // tableau de pointeurs vers les noms des C.S.
extern char *TermSym[TERMSYMMAX];           // tableau vers les symboles terminaux 
extern struct synrule *Rulez[SYNCLASSMAX];  // tableau des différentes règles. 

//=====> CONSERVATION DES COUPLES SHIFT & REDUCE <=================
extern srStatus SrTable[(SYNCLASSMAX+TERMSYMMAX)][(SYNCLASSMAX+TERMSYMMAX)];
extern struct shnode *ShiftList;             // tête de la "Shift List"
extern struct shnode *ReduceList;            // tête de la "Reduce List"
#endif

#define ISSYMBOL(x) (((x) & SYMBOL)==SYMBOL)
#define ISCLASS(x) (((x) & SYMBOL)==CLASS)
#define TOKENAME(x) \
(ISCLASS(x))?(SynClass[x]):(TermSym[x-SYMBOL])


srStatus Shift(ushort stk,ushort inp);
srStatus Reduce(ushort stk,ushort inp);
shnode *mkshnode(ushort stk,ushort inp,shnode *tail);
