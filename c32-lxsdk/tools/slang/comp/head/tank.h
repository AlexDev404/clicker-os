/************************************************************************
 ** Gestion des chaînes de caractères                                  **
 **--------------------------------------------------------------------**
 ** But: Permettre d'écrire dans des "fichiers" de caractères des      **
 **      morceaux de traductions générés par des méthodes "alternative"**
 ************************************************************************/

#define EOT 127
#define DONE "\x7F"
#define TANKCHUNKSIZE 256

typedef struct tnkChunk {
  char data[TANKCHUNKSIZE];
  struct tnkChunk *next;
} tnkChunk;


//-----------------------------------------------------------------------
// tnkInit: préparer l'utilisation du module
void tnkInit(void);

//-----------------------------------------------------------------------
// tnkWhere: récupérer la position actuelle dans le Tank.
char *tnkWhere(void);

//-----------------------------------------------------------------------
// tnkPaste: placer une chaîne sur le tank. (terminée par un \0 qui est
//           ignoré).
void tnkPaste(char *str);

//-----------------------------------------------------------------------
// tnkRead:  lire un texte venant du tank. La lecture s'arrète au 
//           caractère EOT. 
void tnkRead(char *start, FILE *out);

