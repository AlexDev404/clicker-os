/*******************************************************************
 ** NODES & TRANSLATION TREES                                     **
 **---------------------------------------------------------------**
 ** Définitions & macros pour les arbres de traduction.           **
 **---------------------------------------------------------------**
 ** Last debug : pype - oneliner macro to remove lx \r problems   **
 ******************************************************************/

typedef enum tt_node_type {
  TT_NONE=0,      // noeud de type inconnu 
  TT_LITTERAL,    // noeud repérant une valeur de litéral.    (!)
  TT_NAME,        // noeud repérant un identificateur reconnu.(%,#) 
  TT_STANDARD,    // noeud repérant une classe syntaxique ou un mot-clé
  TT_MODEL,       // noeud repérant un modèle de traduction.
  TT_TANK         // noeud repérant un texte dans le tank.
} tt_node_type;

// structure d'un noeud de l'arbre de traduction.
typedef struct tt_node {
  struct tt_node *sibling;   // pointeur vers le "noeud-frère" à droite
  struct tt_node *heir;      // pointeur vers le "fils ainé"
  tt_node_type type;         // type de noeud
  ushort token;              // élément de grammaire correspondant.
  union {
    char *lit_value;   // valeur d'un littéral (en asciiz)
    symnode *symbol;   // informations pour un symbole (nom, type...)
    char *model;       // retenir la chaîne du modèle
    char *text;
  } info;
} tt_node;



// Initialisation des objets mémoire.
void ttInit(FILE *out);
// construire un noeud d'arbre de traduction.
tt_node *ttMakeNode(ushort token,tt_node_type type,...);
// destructeur de noeuds.
void ttFreeNode(tt_node *me);
// renvoyer le ref° noeud fils. (0 pour le fils le + à gauche)
tt_node *ttHeirRef(tt_node *me, int ref);
// Parcourir complètement l'arbre et écrire le texte généré dans 
// le fichier de sortie.
void ttWalkTree(tt_node *root);

char *ttGetLitteral(tt_node *n);

// établir un lien: b devient le "cadet" de a.
#define ttSIBLING_LINK(a,b) a->sibling=b

// construire un noeud standard, en spécifiant la classe, le premier
// fils et le pointeur de réception de ce noeud.
#define ttCREATE_STANDARD(v,h,n) n=tCS(v,h);

void ttNodeDump(tt_node *root,int depth);


static __inline__ tt_node *tCS(ushort var,tt_node *h) 
{
  tt_node *new;
  if (new) sign("Warning: duplicated node creation"); 
  if (!h || h->sibling || h->type!=TT_STANDARD) {
    new=ttMakeNode(var,TT_STANDARD);  
    new->heir=h; 
    ttNodeDump(new,2);
  } else {
    new=h;
    new->token=var;
  }
  return new;
}

// créer un noeud repérant un nom existant (d'un identificateur)
#define ttCREATE_NAME(tk,sym,new) new=ttMakeNode(tk,TT_NAME,sym); ttNodeDump(new,2)

// créer un noeud repérant un littéral ou un symbole "en attente"
#define ttCREATE_LIT(tk,str,new) new=ttMakeNode(tk,TT_LITTERAL,str); ttNodeDump(new,2)

#define ttCREATE_MODEL(str,cls,h,new) if (new) sign("Warning: duplicated node creation"); new=ttMakeNode(cls,TT_MODEL,str); new->heir=h; ttNodeDump(new,2)
 
