/****** STORAGE *************************************** storage.h **
 ** Assurer la conservation des informations sur les classes et   **
 ** les symboles et permettre un accès rapide sur ces éléments.   **
 **---------------------------------------------------------------**
 ** La technique choisie est l'utilisation d'une hashtable recen- **
 **-sant les n° de classe/symbole correspondant à une clé donnée. **
 ** Ceci permet de gagner du temps lorsque les noms deviennent    **
 ** longs (moins de comparaison de chaîne).                       **
 **---------------------------------------------------------------**
 ** Initial Release: Pype 21/11/99                                **
 *******************************************************************/


#define HASHSIZE 64
#define HASHBITW 6
#define INTBITW 8*sizeof(int)

struct Halias {
  ushort id;
  struct Halias *next;
};

int Hash(char *name);
int aliasFind(struct Halias *lst,char *TBL[],char *name);
int symbolFind(char *name);
int classFind(char *name);
