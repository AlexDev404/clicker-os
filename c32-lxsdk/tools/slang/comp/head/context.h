/*************************************************************
 ** Context Subsystem.                                      **
 **---------------------------------------------------------**
 ** Les contextes sont des tables permettant de retenir cer-**
 ** -taines informations à propos de SYMBOLES. Ces tables   **
 ** peuvent être EMPILEES ou DEPILEES pour refleter des vari**
 ** -ations du contexte de travail du compilateur.          **
 **---------------------------------------------------------**
 ** Initial Release: Pype -- ??/04/00                       **
 ** Last Change:     Pype -- 21/05/00 : init & list specs.  **
 ************************************************************/

#define SYMBOLMAXLEN 32
#define BOXSIZE 512

// modes de fonctionnement d'une table dans un contexte.
typedef enum ctxMode {TYPE=0, CLASS=1} ctxMode;
typedef enum ctxInitFlag {SF_NOINIT=0, SF_INITONLY} initFlag;
typedef enum ctxNameFlag {SF_NONAME=0, SF_NAMEDECL, SF_NAMEINIT} nameFlag;

typedef enum symtype {
  ST_VOID=0,           // type inconnu.
  ST_INT,              // un entier
  ST_BOOL,             // un booleen
  ST_STR,              // une chaîne.
  ST_OBJ,              // un objet guidl
  ST_SET,              // un ensemble d'objets
  ST_WIN,              // une fenetre
  ST_FCT               // une fonction
} symtype;

typedef enum symclss {
  SC_VOID=0,     // pas de classe
  SC_CLASS,      // une classe d'objet/fenêtre   (extra: une table de symboles)
  SC_CALLBACK,   // une CallBack
  SC_CONSTANT,   // une constante
  SC_PROP,       // propriété d'un objet/fenêtre (extra: valeur par défaut)
  SC_REG,        // registre d'un objet/fenêtre  (extra: valeur par défaut)
  SC_COMPONENT,  // composant d'un objet/fenêtre (extra: ptr. vers la classe)
  SC_INEVT,      // évènement entrant            (extra: protocole d'appel)
  SC_OUTEVT,     // évènement sortant            (extra: protocole d'appel)
  SC_PARAM,      // paramètre d'une fonction
  SC_VAR,        // variable locale (fonction)
  SC_RETVAL      // valeur de retour             (extra: ?)
} symclss;

typedef enum ctxSpecFlags {
  SF_NONE=0,     // rien n'est spécifié
  SF_MODE=1,     // spécification du mode de recherche (type/classe)
  SF_CLSS=2,     // spécification d'une classe par défaut
  SF_TYPE=4,     // spécification d'un type par défaut
  SF_INIT=8,     // spécification du mode d'initialisation des variables
  SF_LIST=16,    // spécification de la liste-cible de symboles.
  SF_LOCL=32,    // ne chercher que dans le FRAME COURANT.
  SF_MODL=64,    // un modèle existe pour les définitions.
  SF_NAME=128,   // construire un noeud supplémentaire avec le nom du frame.
  SF_XTRN=256    // signale que l'on construit un objet externe.
} ctxSpecFlags;

// ensemble de modèles pour les déclarations
typedef struct declmod {
  char *decl;  // modèle pour construire <declaration>
  char *init;  // modèle pour construire <decl-init>
  char *comb;  // modèle de combinaison
  initFlag flag;
} declmod;

// conserve les informations annexes (specifiers)
typedef struct ctxSpecifier{
  ctxSpecFlags present;   // qu'est-ce qui a été effectivement spécifié
  ctxMode mode;           // recherche par classe/type
  symclss DefClass;       // classe par défaut
  symtype DefType;        // type par défaut
  initFlag initMode;      // mode d'initialisation
  struct symlist **list;  // ordre sur les symboles.
  declmod *Model;            // le modèle pour les définitions.
  nameFlag name;
  struct ctxSpecifier *next;
} ctxSpecifier;


// structure de donnée conservée pour un contexte.
typedef struct ctxFrame{
  char *name;          // nom associé à ce frame.
  ctxSpecifier *spec;  // mode de fonctionnement pour cette table.
  avlTree *syms;       // arbre retenant les informations associées
  struct ctxFrame *next;
} ctxFrame;

// information retenue à propos d'un symbole.
typedef struct symnfo {
  symtype type;        // type de contenu.
  symclss clss;        // classe de symbole.
  int *defval;       // pointeur vers une valeur par défaut

  union {
    avlTree *symbols;  // pour les objets/fenetres,etc. liste des symb définis.
    struct symnode *clss;//pointeur vers la classe d'un identificateur d'objet.
    struct {
      avlTree *symbols;
      struct symlist *params;
    } fctextra;
  } extra;             // informations supplémentaires (fonction du type)
} symnfo;

// noeud dans une liste. Cette structure est utilisée pour construire
// des ensembles ORDONNES d'identificateurs (i.e. pour les paramètres 
// des fonctions.
typedef struct symlist {
  struct symnode *node;
  struct symlist *next;
} symlist;

// noeud dans l'arbre. L'arbre est utilisé pour conserver 
typedef struct symnode{
  char name[SYMBOLMAXLEN];      // emplacement pour le nom (clé)
  symnfo *info;                 // informations complémentaires.
} symnode;

#ifdef __USE_MACROS__
// lire les spécifications courantes 
#define ctxReadSpec() ((ctxStack)?ctxStack->spec:NULL)
// lire le frame de tête.
#define ctxTop() ctxStack
// lire son nom.
#define ctxName() ((ctxStack)?ctxStack->name:"PANIC: Empty context stack!")
// lire le mode courant
//       ctxSpecifier *t=ctxReadSpec();
//#define ctxMode(t) \
//        ((t=ctxReadSpec()) && (t->present & SF_MODE))?t->mode:-1

#else
ctxSpecifier *ctxReadSpec();
ctxFrame *ctxTop();
char *ctxName();
#endif     

extern ctxFrame *ctxStack;
extern ctxSpecifier *TheNullSpecs;
extern char *SymbolTypeNames[];
extern char *SymbolClassNames[];

// Initialisation des objets-mémoire.
void ctxInit (void);

// construire un nouveau SPECIFIER. Les champs non-spécifiés sont
// remplis avec la valeur symbolique 'void' correspondante.
// Ceci permet d'éviter d'avoir à remonter dans la chaîne à la 
// recherche d'un attribut.
ctxSpecifier *ctxMakeSpec(ctxSpecFlags present,...);

// construire un nouveau SPECIFIER à partir du SPECIFIER actuel.
// Les champs non-spécifiés sont repris dans ctxReadSpec.
ctxSpecifier *ctxExtendSpec(ctxSpecFlags present,...);

// Ajouter un SPECIFIER en tête de liste du frame courant.
void ctxPushSpec(ctxSpecifier *spec);

// Récupérer le SPECIFIER précédent.
void ctxPopSpec(void);

// créer une frame vide.
avlTree* ctxNew(void);


// empiler un nouveau frame. Le frame est construit à partir
// d'un nom, d'un specifiers (éventuellement nul) et d'un 
void ctxPush(char *name, ctxSpecifier *spec, avlTree *syms);

// dépiler le frame de tête. Ceci revoie son arbre de symboles.
// Pour éviter des problèmes, on signale une erreur si on tente
// de dépiler le TopLevel.
avlTree *ctxPop(void);

// effectuer une recherche dans la pile de contextes.
symnode *ctxFind(char *name);

// ajouter une information dans le frame de tête de pile.
symnode *ctxInsert(char *name, symnfo *info);

// Construire des informations à propos d'un symbole.
// Appels:
// mSI(#OBJ|#WIN,%CLASS,<avlTree>) 
// mSI(#ANY,%INEVT|%OUTEVT,<symList>)
// mSI(#OBJ|#WIN,%CONST|%REG|%PROP|%VAR,<default>,<class>)
// mSI(#ANY,%CONST|REG|%PROP|%VAR,<default>)
// mSI(#OBJ,%COMP,<class>)
// mSI(#FCT,%COMP,<avlTree>,<symList>)
// mSI(#FCT,%CALL,<symList>)
// mSI(#ANY,%RETVAL|%PARAM)
symnfo *makeSymbolInfo(symtype type,symclss clss,...);

// lire le mode courant.
ctxMode ctxGetMode();

symnode *ctxSeekFrame(ctxSpecifier *spec,avlTree *symbols, int first);

// tableau permettant de relier les SC_xxx aux GC_xxx correpondants
extern ushort classConverter[];
extern ushort typeConverter[];

