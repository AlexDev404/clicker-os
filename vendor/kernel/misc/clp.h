/**** Command Line Processor ******************************
 ** Lire et traiter automatiquement la ligne de commande **
 ** sur base de filtres pour les options.                **
 **********************************************************/
#define DBCLP DBMISC
#define CLPSETMAX 16

// command line description
struct clpArg {
  int c;                // amount of valid arguments
  char **v;            // arguments
};
typedef struct clpArg clpArg;

// a filter (function attached to an option)
struct clpFilter {
  char *optname;        // parameter name
  int (*process)(clpArg arg,int from); // processing function
  char *hint;
};
typedef struct clpFilter clpFilter;

// a set of filter (options group)
struct clpSet {
  char *who;               // prefix
  int numb;                // number of defined filters - don't forget it
  char *hint;              // a help message for describing the group
  clpFilter fls[CLPSETMAX];// the filters themselves
  struct clpSet *next;          // remaining filters 
};
typedef struct clpSet clpSet;
extern clpSet *clpOptions;

int clpProcess(clpSet *s,clpArg arg);

clpFilter *clpFind(clpSet *,char *option);

int clpRemove(clpArg *arg,int which,int many);

void clpHint(clpSet *);



