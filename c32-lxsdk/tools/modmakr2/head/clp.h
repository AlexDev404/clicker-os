/**** Command Line Processor ******************************
 ** Lire et traiter automatiquement la ligne de commande **
 ** sur base de filtres pour les options.                **
 **********************************************************/
#define DBCLP DBMISC
#define CLPSETMAX 16

// description d'une ligne de commande.
struct clpArg {
  int c;                // nombre d'arguments valides
  char **v;            // arguments
};
typedef struct clpArg clpArg;

// un filtre (i.e. une fonction attachée à une option).
struct clpFilter {
  char *optname;        // symbole de l'option
  int (*process)(clpArg arg,int from); // fonction de traitement
  char *hint;
};
typedef struct clpFilter clpFilter;

// un ensemble de filtres (i.e. un groupe d'options).
struct clpSet {
  char *who;               // code du programme responsable (préfixe)
  int numb;                // nombre de filtres
  char *hint;              // message commentant l'option
  clpFilter fls[CLPSETMAX];// filtres
  struct clpSet *next;          // reste des filtres a traiter.
};
typedef struct clpSet clpSet;
extern clpSet *clpOptions;

// traiter les arguments de la ligne de commande. Renvoie le nombre
// d'arguments restant dans la nouvelle ligne de commande.
int clpProcess(clpSet *s,clpArg arg);

// trouver le filtre adapté à une option dans un ensemble. Cherche d'abord
// une correspondance dans les préfixes, puis, dans le préfixe correspondant,
// une correspondance exacte du reste. 
clpFilter *clpFind(clpSet *,char *option);

// retirer un des parametres (dont on donne l'indice) de la liste des arguments
int clpRemove(clpArg *arg,int which,int many);

// afficher les indices d'utilisation.
void clpHint(clpSet *);


// quelques macros pour la presentation . . .
// Ces macros supposent que le filtre CLP respecte la présen-
// -tation standard des parametres.
#define GET_ARG(p) (*((arg.v)+(from)+(p)))
#define CHK_ARG(n,name) clpCheck(arg,from,n,name) 
#define CLN_ARG(tot) clpRemove(&arg,from,tot); return arg.c-tot
#define CLPFILTER(nom) int nom(clpArg arg,int from)
