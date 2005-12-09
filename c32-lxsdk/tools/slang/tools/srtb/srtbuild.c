/****** srtbuild ** analyseur de grammaire *************************
 ** main module                                                    *
 ** but: produire la table SR, la liste des classes syntaxiques et *
 ** des symboles terminaux.                                        *
 **----------------------------------------------------------------*
 ** Initial Release : Pype - 20-11-99                              *
 ******************************************************************/

#define __SRTBUILD_C__

#include "global.h"
#include "textfile.h"
#include "storage.h"
#include "srtbuild.h"
#include "init.h"

int nbBugs=0;

//=====> VARIABLES GLOBALES <======================================
FILE *grammar;   // fichier d'entrée: description de la grammaire.
FILE *srout;     // fichier de sortie: table sr.

//=====> CONSERVATION DES INFORMATIONS SUR LA GRAMMAIRE <==========
int NbClass=1;
int NbSymbol=1;
char *SynClass[SYNCLASSMAX];         // tableau de pointeurs vers les noms des C.S.
char *TermSym[TERMSYMMAX];           // tableau vers les symboles terminaux 
struct synrule *Rulez[SYNCLASSMAX];  // tableau des différentes règles. 

//=====> CONSERVATION DES COUPLES SHIFT & REDUCE <=================
enum srstatus SrTable[SYNCLASSMAX+TERMSYMMAX][SYNCLASSMAX+TERMSYMMAX];
struct shnode *ShiftList;             // tête de la "Shift List"
struct shnode *ReduceList;            // tête de la "Reduce List"


//===================================================================
// ROUTINE PRINCIPALE
//===================================================================

int main(int argc,char *argv[])
{
  int curclss;             // no de la classe en cours de traîtement
  int i,j;
  clpArg arg={argc,argv};
  
  clpLocal.next=clpOptions;
  clpOptions=&clpLocal;
  clpProcess(clpOptions,arg);

  enter(DBMAIN,"main");
  sign("initializing...");
  init();

  htmlWriteTable(fopen("debug0.html","w"),"init stage");

  //---[1]- Lit la grammaire -(règles 1.a et 1.b)-------------------
  sign("reading grammar");    // extrait les règles de grammaire,
  while (!feof(grammar)) {    // construit les tables de "noms" et 
    sign("$");
    if(curclss=ReadGrammar())    // construit les règles SHIFT pour les
      BuildShiftList(curclss);  // règles de productions trouvées.
    sign(".");
  };
  sign("done\n\n");
  CreateDistClass();          // ajouter la règle pour la V.D.

  htmlWriteTable(fopen("debug1.html","w"),"Before processing ShiftList");

  sign("Grammar Summary:\n");
  sign(" %i Synactic classes - %i Terminal Symbols\n",NbClass,NbSymbol);
  sign("Main Syntactic class is %s\n",SynClass[DISTING]);
  sign("Syntactic Classes names:\n");
  for(i=0;i<NbClass;i++) sign("<%s>\n",TOKENAME(i));
  sign("Terminal Symbols:\n");
  for(i=0;i<NbSymbol;i++) sign("%s -- ",TOKENAME(i+SYMBOL));
  
  //---[2]- Traite la liste de "shifts" en attente. -(règle 1.c)----
  sign("Processing ShiftList");
  ProcessShift();
  sign("done\n\n");

  htmlWriteTable(fopen("debug2.html","w"),"After processing ShiftList");

  //---[3]- Inspecte la table ----------------------(règle 2.a)-----
  sign("Building ReduceList\n");       // pour chaque couple "shift"
  for (i=1;i<=NbClass;i++) {           // ou STACK est une classe,
    sign("sweeping <%s>",SynClass[i]);// ajouter un couple "REDUCE"
    for(j=SYMBOL;j<=NbSymbol+SYMBOL;j++){         // adapté
      if (SrTable[i][j]==SHIFT) {
	BuildReduce(i,j);
      }
      sign(".");
    }
    sign("\n");
  }
  sign("done\n\n");
  
  sign("Processing ReduceList");
  ProcessReduce();
  sign("done\n\n");
  
  sign("Grammar Processing Over.");
  sign("Saving Results");
  
  WriteFiles();
  leave();
  exit(nbBugs);
};



//=================================================================
// Lire une règle de grammaire hors du fichier grammaire.
//-----------------------------------------------------------------
// Renvoie le numéro de la classe lue.
//=================================================================
int ReadGrammar(void)
{
  char buf[IDMAXLEN];   // tampon pour lire les composants
  ushort defined;       // classe de grammaire définie
  synrule *rule;        // règle de production actuelle.
  
  char c;
  
  enter(DBSUB,"Read Grammar");
  
  if (tkSeek('<')){
    sign("end of file !");
    leave();
    return 0;          // atteindre le nom de la classe définie.
  }
  tkExtract(buf,'>',IDMAXLEN);
  defined=classFind(buf);

  sign("analyzing definition of <%s> (class #%i)\n",buf,defined);
  if(Rulez[defined]) {
    tkError("ERROR: redefinition of <%s>\n",buf);
  }
  tkFind(':');
  tkFind('(');
  c='(';
  rule=(synrule *)calloc(sizeof(synrule),1); //prule=0;
  rule->next=NULL;
  rule->lenght=0;
  while (c!=')') {
    switch(c) {
    case '|':          // nouvelle règle de production
      if (!rule->lenght) {
	fprintf(stderr,"WARNING: empty rule!");
      }
      else {
	synrule *oldrule=rule;
	sign("starting new rule...");
	rule=(synrule *)calloc(sizeof(synrule),1); 
	rule->lenght=0;
	rule->next=oldrule;
      }
      sign("\n");
      break;
    case '\'': {       // début d'un symbole
      ushort symbol;
      sign("extracting symbol...");
      tkExtract(buf,'\'',IDMAXLEN);
      symbol=symbolFind(buf);
      rule->tokens[rule->lenght]=SYMBOL+symbol;
      sign("sym%i  ",symbol);
      rule->lenght++;
    }
    break;
    case '<': {         // début d'une classe
      ushort clss;
      sign("extracting class...");
      tkExtract(buf,'>',IDMAXLEN);
      clss=classFind(buf);
      sign("cls%i  ",clss);
      rule->tokens[rule->lenght]=clss;
    }
    rule->lenght++;
    break;
    default:           // passer le reste.
      sign("#%c#",c);       // one skipped character.
      break;
    }
    c=tkGet();
  }
  sign("read over");
  if(!rule->lenght) {
    fprintf(stderr,"WARNING: empty rule!");
    if(rule->next) rule=rule->next;
    else {
      fprintf(stderr,"ERROR: no definition for class %i",defined);
      exit(-2);
    }
  }
  Rulez[defined]=rule;
  leave();
  return defined;
}
  
//--------------------------------------------------------------
// Règle 1a
// ajouter un shift entre la variable distinguée et le symbole $
void CreateDistClass(void)
{
  Shift(SBAR,DISTING);
  Reduce(DISTING,SBAR);
}

//-------------------------------------------------------------
// Règle 1b
// parcourir les règles de grammaire d'une classe donnée et ajouter
//    les couples "shift" correspondant. Les couples du type (symb.class)
//    sont également ajoutés à la liste de shift à traîter par la règle 1c
void BuildShiftList(int clss)
{ 
  synrule *rule;       // liste des règles restant à analyser.
  ushort pos;          // position actuelle dans la règle analysée
  ushort ct;           // symbole/classe rule->token[pos]
  ushort nt;           // symbole/classe rule->token[pos+1]
  enter(DBSUB,"BuildShift");

  sign("building shifts for class <%s> (class #%i)\n",SynClass[clss],clss);
  for(rule=Rulez[clss]; rule; rule=rule->next) {
    pos=0; ct=rule->tokens[0];
    sign("RULE=%ac",RULEMAXLEN,rule->tokens);
    while (pos+1<rule->lenght) {
      nt=rule->tokens[pos+1];
      Shift(ct,nt);
      ct=nt;
      pos++;
    }
    sign("NEXT RULE\n");
  }
  leave(); 
}

//-----------------------------------------------------------------
// Règle 1c
// Retirer l'élément de tête de ShiftList et effectuer toutes les
//    substitutions possibles de CLASS par le premier composant 
//    de chaque règle de CLASS.
void ProcessShift(void)
{
  synrule *rule;    // liste des règles pour une classe
  shnode *node;     // contient temporairement une paire de la liste
  ushort clss;
  enter(DBSUB,"ProcessShift");

  while (ShiftList) {
    sign("IN=");
    node=ShiftList; 
    ShiftList=ShiftList->next;
    sign("(%s , %s)-->",
	 TOKENAME(node->stk),
	 TOKENAME(node->inp));
    clss=node->inp;
    sign("class #%i",clss);
    for (rule=Rulez[clss]; rule; rule=rule->next) {
      sign("(%s , %s) ",TOKENAME(node->stk),TOKENAME(rule->tokens[0]));
      Shift(node->stk,rule->tokens[0]); // rajout possible ds S.L.
    }
    sign("\n");
    cfree(node);
  }
  leave();
}


//------------------------------------------------------------------
// Règle 2.b: soit un couple SHIFT(X , Y) ou X est une classe
// On crèe un couple REDUCE pour chaque dernier lexème d'une règle
// de production de X.
void BuildReduce(ushort stk,ushort inp)
{
  synrule *rule;
  int pos;
  enter(DBSUB,"Build Reduce List");
  sign("SHIFT found between %s and %s\n",TOKENAME(stk),TOKENAME(inp));
  sign("searching last tokens in rules for %s\n",TOKENAME(stk));
  for(rule=Rulez[stk]; rule; rule=rule->next) {
    pos=rule->lenght; 
    //    while(pos<RULEMAXLEN && rule->tokens[pos]!=VOID) pos++;
    sign("last token: %s (rule lenght %i)",TOKENAME(rule->tokens[pos-1]),pos);
    Reduce(rule->tokens[pos-1],inp);
  }
  leave();
}

void ProcessReduce(void)
{
  synrule *rule;    // liste des règles pour une classe
  shnode *node;     // contient temporairement une paire de la liste
  ushort clss;

  enter(DBSUB,"Process Reduce List");  
  while (ReduceList) {
    sign("IN=");
    node=ReduceList; 
    ReduceList=ReduceList->next;
    sign("(%s , %s)-->",TOKENAME(node->stk),TOKENAME(node->inp));
    clss=node->stk;
    sign("class #%i",clss);
    for (rule=Rulez[clss]; rule; rule=rule->next) {
      sign("(%s , %s) ",
	   TOKENAME(rule->tokens[rule->lenght-1]),
	   TOKENAME(node->inp));
      Reduce(rule->tokens[rule->lenght-1],node->inp); 
      // rajout possible ds reduceList par Reduce(,).
    }
    sign("\n");
    cfree(node);
  }
  leave();
}

void WriteFiles(void)
{
  enter(DBSUB,"Write Files");
  
  listKeyWords();
  WriteEnum(); 

  CheckNames();

  if ((appStat & HUMAN) == HUMAN) {
    FILE *html;
    html=fopen(humanoutname,"w");
    if (html)
      htmlWriteTable(html,"SR table for grammar file");
  }  
  WriteRulez();
  WriteSrTable();

  leave();
}

