/**** Command Line Processor ******************************
 ** Lire et traiter automatiquement la ligne de commande **
 ** sur base de filtres pour les options.                **
 **********************************************************/
#define __MISC__
#include "global.h"
#include <stdio.h>
#ifdef __NETWORK__
#include "sdbc.h"
#endif
//=================================================================
// traiter les arguments de la ligne de commande. Renvoie le nombre
// d'arguments restant dans la nouvelle ligne de commande.
//=================================================================
int clpProcess(clpSet *s,clpArg arg) 
{
  int curr=1;
  clpFilter *fil=NULL;

  stdebug=stderr;
  while (curr<arg.c) {
    fil=clpFind(s,*(arg.v+curr));
    if (fil) {
#ifdef __VERBOSE__
      fprintf(stderr,"processing option %s",*(arg.v+curr));
#endif
      arg.c=fil->process(arg,curr);
#ifdef __VERBOSE__
      fprintf(stderr,"\n");
#endif
    }
    else {
      printf("no such option %s\n",*(arg.v+curr));
      curr++;
    }
      
  }
#ifdef __VERBOSE__
  fprintf(stderr,"options processing over\n");
#endif
}

//==========================================================================
// trouver le filtre adapt‚ … une option dans un ensemble. Cherche d'abord
// une correspondance dans les pr‚fixes, puis, dans le pr‚fixe correspondant,
// une correspondance exacte du reste. 
//==========================================================================
clpFilter *clpFind(clpSet *s,char *option)
{

  while(s) {
    if ((strlen(option)>=strlen(s->who))
	&& strncmp(option,s->who,strlen(s->who))==0) {
      int i=0;
      char *rem=option+strlen(s->who);
      while (i<s->numb) {
	if (strcmp(rem,s->fls[i].optname)==0)  return &(s->fls[i]);
	i++;
      }
    }
    s=s->next;
  }
  return NULL;
}

//==========================================================================
// retirer des parametres (dont on donne l'indice) de la liste des arguments
//==========================================================================
int clpRemove(clpArg *arg,int which,int many)
{
  int i;
  for (i=which;i<(arg->c-many);i++)
    *(arg->v+i)=*(arg->v+i+many);
  *(arg->v+arg->c);
}

//==========================================================================
// v‚rifier qu'il reste assez d'arguments dans la ligne de commande.
// On considere comme arguments toutes les entrees de arg suivant from et
// commencant par un autre caractere que + ou -
//==========================================================================
void clpCheck(clpArg arg,int from, int many, char *in)
{
  if (arg.c<=from+many) {
    fprintf(stderr,"wrong number of arguments for %s"
	    "(at least %i required)\a\n",in,many);
    exit(-1);
  }
}


//===========================================================================
// afficher l'aide sur les options
//==========================================================================
void clpHint(clpSet *s)
{
  int i;
  while (s) {
    printf("\nOptions possibles :\n");
    printf("Groupe \"%s\" (%s...):\n",s->hint,s->who);
    for (i=0;i<s->numb;i++)
      printf("* %s\t:%s\n",s->fls[i].optname,s->fls[i].hint);
    printf("\n");
    s=s->next;
  }
}

//===========================================================================
// FONCTIONS DE GESTION DES OPTIONS PREDEFINIES
//==========================================================================

// modifier la profondeur jusqu'… laquelle on accepte de voir apparaŒtre les
// messages de mise au point.
int DebugSetLevel(clpArg arg,int from) 
{
  clpCheck(arg,from,1,"-dblevel");
  DbLvl=atoi(*(arg.v+from+1));
  if (DbLvl>DEBUGMAXDEPTH) DbLvl=DEBUGMAXDEPTH;
  clpRemove(&arg,from,2);
  return arg.c-2;
}

// modifie les CLASSES de fonctions pouvant faire apparaŒtre des messages.
int DebugSetMask (clpArg arg,int from)
{
  clpCheck(arg,from,1,"-dbmask");
  DbMsk=atoi(*(arg.v+from+1));
  clpRemove(&arg,from,2);
  return arg.c-2;
}

static void _debugCloser()
{

  fprintf(stderr,"closing debug file ;)\n");
  fclose(stdebug);
}

// modifier le fichier vers lequel les messages de mise au point sont ‚mis
int DebugSetFile (clpArg arg,int from)
{
 fprintf(stderr,"*");
  clpCheck(arg,from,1,"-dbfile");
 fprintf(stderr,"*");
 stdebug=fopen(*(arg.v+from+1),"w");
 fprintf(stderr,"*");
 clpRemove(&arg,from,2);
 fprintf(stderr,"*");
 return arg.c-2;
}

extern int DbNoKey;

int DebugNokey (clpArg arg,int from)
{
  clpCheck(arg,from,0,"-dbnokey");
  DbNoKey=1;
  clpRemove(&arg,from,1);
  return arg.c-1;
}


int clpHelp(clpArg arg,int from);

//===========================================================================
// OPTIONS PREDEFINIES
//===========================================================================

clpSet clpDefault={
  "--",1,"commandes g‚n‚rales",{
    {"help",clpHelp,"Afficher cette aide"}
  },
  NULL
};

clpSet clpDebug={
  "-db",4,"Gestion du module de mise au point",{
    {"level",DebugSetLevel,"changer le niveau maximal de debug visible"},
    {"mask",DebugSetMask,"changer le masque pour les messages de debug"},
    {"file",DebugSetFile,"choisir le fichier vers lequel les messages d'erreur sont envoy‚s"},
    {"nokey",DebugNokey,"mode non-interactif"},
  },&clpDefault
};
#ifdef __NETWORK__
clpSet clpSdb={
  "-net",3,"Gestion de l'acces au Server DataBase (SDB)",{
    {"file",SdbSetFile,"fixer le nom du fichier contenant la position de SDB"},
    {"at",SdbSetMachine,"-netat <nom de domaine> <nø de port>"},
    {"nosdb",SdbKeyb,"ne pas utiliser le service SDB."},
  },&clpDebug
}; 
clpSet *clpOptions=&clpSdb;
#else
clpSet *clpOptions=&clpDebug;
#endif
int clpHelp(clpArg arg,int from) {
  clpHint(clpOptions);
  exit(0);
}

