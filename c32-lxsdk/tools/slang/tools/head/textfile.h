/*** Miscellaneous ** misc.h *******************************************
 ** Fournir les opérations de base sur les fichiers texte             **
 **-------------------------------------------------------------------**
 ** Initial Release: Pype - 21/11/99                                  **
 **********************************************************************/
#define LINEMAXLEN 256

//======================================================================
// TK stuffs: lire des TOKEN hors du fichier texte                 
//======================================================================

#define ENDOFLINE 0x0A            // caractère de fin de ligne
#define COMMENTCH '#'             // début de commentaire
#define PREPROCCH '%'             // annonce une meta-commande (include)


typedef struct flist{
  FILE *desc;       // descripteur de fichier pour le fichier ouvert.
  int lineno;       // numéro de ligne actuelle
  int nested;       // est-ce un fichier inclus depuis un autre ??
  char *name;       // nom du fichier.
  struct flist *next; // reste des fichiers.
}flist;

extern flist *tkFile;

FILE *tkOpen(char *base,char *ext);
void tkExtract(char *tgt,char end,int max);
void tkFind(char begin);
char tkGet(void);
void htmlWriteTable(FILE *f,char *text);


extern char *inputname;
extern char *outputname;

#define MKFILENAME(file,nom,ext) \
  strcpy(file,nom); \
  strcat(file,ext) 

#define tkError(msg,arg) \
  fprintf (stderr,"line %i in file %s:",tkFile->lineno,tkFile->name);\
  fprintf (stderr,msg,arg);\
  fatal(NULL)
