/**** Command Line Processor ******************************
 ** Automatically read and process command line options  **
 ** based on options filters                             **
 **********************************************************/
#include "global.h"
#include <stdio.h>
#include <stdlib.h>
#ifdef __NETWORK__
#include "sdbc.h"
#endif
//=================================================================
// Process all known command lines arguments. Returns amount of
// remaining arguments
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
      if (*(arg.v+curr)[0]=='-')
	printf("no such option %s\n",*(arg.v+curr));
      curr++;
    }
      
  }
#ifdef __VERBOSE__
  fprintf(stderr,"options processing over\n");
#endif
  return arg.c;
}

//==========================================================================
// Find a filter that matches an option
// We first look for a match in the prefixes then an exact match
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
// Removes parameters (given an index) from the arguments list
//==========================================================================
int clpRemove(clpArg *arg,int which,int many)
{
  int i;
  for (i=which;i<(arg->c-many);i++)
    *(arg->v+i)=*(arg->v+i+many);
  *(arg->v+arg->c);
}

//==========================================================================
// Check there are still enough args in command line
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
// Displays options help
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
// PREDEFINED OPTIONS
//==========================================================================

// Changes depth for debug messages
int DebugSetLevel(clpArg arg,int from) 
{
  clpCheck(arg,from,1,"-dblevel");
  DbLvl=atoi(*(arg.v+from+1));
  if (DbLvl>DEBUGMAXDEPTH) DbLvl=DEBUGMAXDEPTH;
  clpRemove(&arg,from,2);
  return arg.c-2;
}

//  changes function CLASSES that display messages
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

// changes the file that will catch debug messages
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


int clpHelp(clpArg arg,int from);

//===========================================================================
//===========================================================================

clpSet clpDefault={
  "--",1,"generic commands",{
    {"help",clpHelp,"Display this help"}
  },
  NULL
};

clpSet clpDebug={
  "-db",3,"Debug module management",{
    {"level",DebugSetLevel,"select maximal debug depth"},
    {"mask",DebugSetMask,"select function classes mask (65535 for all)"},
    {"file",DebugSetFile,"select file for debug display"},
  },&clpDefault
};
#ifdef __NETWORK__
#else
clpSet *clpOptions=&clpDebug;
#endif
int clpHelp(clpArg arg,int from) {
  clpHint(clpOptions);
  exit(0);
}

