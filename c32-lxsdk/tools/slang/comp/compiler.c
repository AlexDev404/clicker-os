/*****  **    ******  **   ** ******
 **     **    **  **  ***  ** **
 *****  **    ******  ** * ** ** ***     Kernel / Module
    **  **    **  **  **  *** **  **
 *****  ***** **  **  **   ** ******/

#define HEADER ""
#define TRAILER ""

#include "global.h"
extern clpSet clpLocal;
extern int errorCount;
extern int lineNo;
extern FILE *output;
extern int module;
int input;


fileslist *toCompile=NULL;

// vérifier si la règle de production p "colle" avec le contenu de la pile.
int match(int pos)
{
  struct rule *r=&(RulesTab[pos]);
  int i=RULEMAXLEN-1;
  enter(DBSUB | DBMISC,"match");
  sign("testing rule %i\n",pos);
  while(i>=0 && r->items[i]!=GC_VOID) {
    sign("checking match for %i",i);
    sign("symbol expected: %s\n",TokenName[r->items[i]&0xFFFF]);
    sign("symbol found:    %s\n",TokenName[stkRef(RULEMAXLEN-1-i)->token]);
    if (stkRef(RULEMAXLEN-1-i)->token!=r->items[i]) return intleave(0);
    i--;
  }
  sign("ok\n");
  leave();
  return 1;
}
  
// fonction-oracle: recherche une valeur dans la table sr
// pour l'instant, c'est assez inutile, vu que la table sr
// n'est pas compressée, mais...
SR_VALUE srTable(ushort s,ushort i)
{
  ushort seek;
  ushort length;
  SR_VALUE sr;

  enter (DBSUB|DBMISC,"srTable(s,i)");
  sign("inspecting SR (%i, %i):\n",s,i);
  sign("* top of stack : %s\n",TokenName[s]);
  sign("* input :        %s\n",TokenName[i]);
  /* TRICK --> */
  if (s==GC_VOID){
    leave();
    return SR_SHFT;
  }
  /* <-- TRICK */
  seek=SrIdx[s];
  i-=(NBCLASS-1);
  sign("* seeking from %i",seek);
  while(i) {
    sign(".");
    length=(SrDta[seek]>>2)+1;
    sr=SrDta[seek]&3;
    if (i<length) i=0;
    else i-=length;
    seek++;
  }
  sign("\n");
  sign("* value :        ");
  switch(sr) {
  case SR_SHFT:
    sign("shift\n");
    break;
  case SR_RDCE:
    sign("reduce\n");
    break;
  default:
    sign("error\n");
    break;
  }
  anykey();
    leave();
  
  return sr;
}
// En fonction du symbole au sommet de la pile, essayer de trouver une 
// règle de production qui pourrait s'appliquer (et la déclencher si 
// possible). Si aucune règle ne s'applique, on arrête la compilation et
// on génère une erreur.
void tryReduce(void)
{
  ushort topToken=stkRef(0)->token;
  int lo=RuleIdx[topToken];
  int hi=RuleIdx[topToken+1]-1;
  int p;

  enter(DBSUB,"Try Reduce");
  sign("top token is %s => (%i,%i)",TokenName[topToken],lo,hi);

  for(p=hi;p>=lo;p--)
    if (match(p)){
      sign("match found with production rule %i\n",p);
      sign("executing action %x\n",RulesTab[p].action);
      RulesTab[p].action();
      leave();
      return;
    }
  sign("whoops...\n");
  stkDump();
  compError("severe parse error");
  error("compilation stopped.");
}

// action "shift": on va devoir reconnaître la "classe" du symbole
//    pour demander de plus amples informations (si nécessaire).
//    On construit ensuite le noeud d'arbre et on le "push" sur la pile.
//    Pour finir, on lit le token suivant sur l'entrée. (que l'on renvoie)
int doShift(int input)
{
  tt_node *newnode=NULL;
  enter(DBSUB,"doShift");
  if (IS_LITTERAL(input)) {
    // le symbole est un littéral -> récupérer le texte analysé.
    sign("making a litteral node: ");
    newnode=ttMakeNode(input,TT_LITTERAL,getLex());
    if (!newnode) fatal("not enough memory :(");
    sign("text=%s\n",newnode->info.lit_value);
  }
  else if(IS_NAME(input)) {
    // le symbole est un nom d'identificateur connu -> infos.
    sign("making a name node: ");
    newnode=ttMakeNode(input,TT_NAME,lexGetInfo());
    sign("name=%s\n",newnode->info.symbol->name);
  }
  else
    /* newnode=*/ttMakeNode(input,TT_STANDARD);
  
  stkPush(stkMakeElem(input,newnode));
  leave();
  return scan();   
}  


// détecter la présence du pattern terminal (i.e. la variable distinguée
// en tête de pile (précédée du symbole SBAR) et une fin de fichier sur 
// le fichier d'entrée.
int finalPattern(int inp)
{
  return (stkRef(0)->token==(GC_VOID+1)) && 
    (stkRef(1)->token==GS_END_OF_INPUT) &&
    (inp==GS_END_OF_INPUT);
}

void compile()
{
  int sr;
  
  enter (DBMAIN,"compile");
//----[3]-> boucle principale <----------------------------------------
  // consulte la table SR à partir des données présentes et lance
  // l'action demandée. Si aucune action n'est précisée, une erreur est
  // affichée et la compilation s'arrête.
  while (!finalPattern(input)) {
    sign(".");
    sr=srTable(stkRef(0)->token,input);
    if (sr==SR_SHFT) {
      sign("S");
      input=doShift(input);
    }
    else if (sr==SR_RDCE) {
      sign("R");
      tryReduce();
    }
    else {
      fprintf(stderr,"%s:\n",toCompile->filename);
      fprintf(stderr,"syntax error on line %i:",lineNo);
      fprintf(stderr,"unexpected %s\n",TokenName[input]);
      exit(-1);
    }
    stkDump();
    sign("input = %s\n",TokenName[input]);
    anykey();
  }
  leave();
}



// routine principale:
int main(int argc,char *argv[])
{
  int sr;

  clpArg arg={argc,argv};

  clpLocal.next=clpOptions;
  clpOptions=&clpLocal;
  clpProcess(clpOptions,arg);

//----[1]-> Initialisation <-------------------------------------------
  init();
  enter(DBMAIN,"main");
  sign("preparing...\n");
  initLex();
//----[2]-> préparer l'analyseur syntaxique. <-------------------------
  stkPush(stkMakeElem(GS_END_OF_INPUT,NULL));
  stkDump();

  anykey();
  input=scan();
  declareFile(toCompile->filename);
  sign("compiling");

  compile();
  if (errorCount) {
    fprintf(stderr,(errorCount>1)?
	    "There were %i errors\n":
	    "There was %i error\n",errorCount);
  } else {
    sign("done.\n Generating code...");
    generateDeclarations();

    fprintf(output,"\n\n");
    if (module) {
	fprintf(output,"\nextern kdefService define_services[];\n"
		"extern kdefSyms export_symbols[];\n"
		"extern kdefServer export_servers[];\n"
		"extern kdefClient define_clients[];\n");

	fprintf(output,"kdefModule moduleLinkInfos={\n"
		"magic:{'L','I','N','K'},\n"
		"svc:define_services,\n"
		"syms:export_symbols,\n"
		"srv:export_servers,\n"
		"clients:define_clients\n};\n\n"
		);
    }

    fprintf(output,"\n\n");
    generateSubTrees();
    fprintf(output,"\n\n");
    fprintf(output,"%s",HEADER);

    ttWalkTree(stkRef(0)->node);

    fprintf(output,"%s",TRAILER);
  }
  leave();
  return 0;
}
  
