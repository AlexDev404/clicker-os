/****** RULEZ.C ********************************************
 ** Transformer les règles de grammaire vers le format    **
 ** requis par le compilateur et vérifier qu'elles seront **
 ** compréhensible par un analyseur à précédence faible.  **
 **-------------------------------------------------------**
 ** Initial Release: PYPe - feb 2000 ?                    ** 
 ** Last Change: PYPE - 15-4-00 : index                   **
 ** Last Debug:  PYPE - 15-4-00 : C syntax correction     **
 ***********************************************************/
#include "global.h"
#include "rulez.h"

char *RuleErrors[]={
  "ERROR: identical rules with producing different classes\a\n",
  "WARNING: suffix rule exists!\a\n"
};

// véritable taille maximale des regles de production.
ushort RuleTrueMaxLength=0;

// table intermédiaire: elle contient, pour chaque lexème, une
// liste donnant les règles terminées par ce lexème par ordre 
// croissant de taille.
ruleout **RulesTab;


//--------------------------------------------------------------
// Vérifie si S est suffixe de la règle R
int ruleIsSuffix(ruleout *r,ruleout *s)
{
  ushort pr,ps;
  enter(DBSUB|DBMISC,"Rule is sufix ?");

  pr=r->length - s->length;
  sign("starting at offset %i",pr);
  sign("-- test length is %i",s->length);
  for(ps=0;(ps<s->length) && (r->tokens[pr]==s->tokens[ps]);ps++) {
    sign("%i == %i",r->tokens[pr],s->tokens[ps]);
    pr++;
  }
  leave();
  return (ps==s->length);
}

//--------------------------------------------------------------
// vérifie si les règles R1 et R2 sont identiques ou non.
int ruleAreSame(ruleout *r1, ruleout *r2)
{
  ushort p;
  if (r1->hash!=r2->hash)
    return 0;
  for(p=0;p<r1->length && r1->tokens[p]==r2->tokens[p];p++);
  return (p==r1->length);
}

//--------------------------------------------------------------
// construire une "règle prête" à partir d'une règle lue.
// s    = règle telle qu'elle a été lue
// clss = classe produite
// no   = numéro de règle pour cette classe (1->n)
// tail = règles suivantes
ruleout *mkRule(synrule *s,ushort clss,ushort no,ruleout *tail)
{
  ruleout *temp;
  ushort i;
  sign("making rule %i for class %s\n",no,TOKENAME(clss));
  temp=(ruleout *)calloc(sizeof(ruleout),1);
  temp->length=s->lenght;
  temp->tokens=s->tokens;
  temp->next=tail;
  temp->clss=clss;
  temp->no=no;
  for (i=0;i<s->lenght;s++) temp->hash+=s->tokens[i];
  return temp;
}

//-----------------------------------------------------------------
// insérer une règle R dans une liste de règles L. Renvoie la tête
// de la liste ainsi créée.
// On suppose que la liste est triée par ordre décroissant. L'inser-
// -tion préserve cet ordre.
ruleout *insertRule(ruleout *l,ruleout *r)
{
  ruleout *curr;         // règle inspectée
  ruleout *prev=NULL;   // règle précédant CURR;

  enter(DBSUB | DBMISC,"insert Rule");
    
  sign("rule for class %s\n",TOKENAME(r->clss));
  if (r->length>RuleTrueMaxLength) RuleTrueMaxLength=r->length;
  sign("checking list");

  // première condition: aucune règle plus petite n'est suffixe de
  // la règle ajoutée...
  for (curr=l;curr && curr->length<r->length;curr=curr->next) {
    sign("tokens are curr: %s and r: %s. ",TOKENAME(curr->clss),
	 TOKENAME(r->tokens[r->length-curr->length-1]));
    if (SrTable [r->tokens[(r->length)-(curr->length)-1]]
	        [curr->clss]== SHIFT
	&& ruleIsSuffix(r,curr)) {
      sign("ERROR: conflict with rule %i of class %s\n",
	   curr->no,TOKENAME(curr->clss));
#ifdef __STOP_ON_ERRORS__
      error(RuleErrors[1]);
#else
      fprintf(stderr,RuleErrors[1]);
      anykey();
#endif
    }
    prev=curr;
    sign(".");
  }

  // deuxième condition: il n'existe pas de règle identique (pour des 
  // classes différentes).
  for (;curr && curr->length==r->length;curr=curr->next) {
    if (ruleAreSame(r,curr))  {
      sign("ERROR: conflict with rule %i of class %s\n",
	   curr->no,TOKENAME(curr->clss));
      error(RuleErrors[0]);
    }
    prev=curr;
    sign("o");
  };
  sign("\n");
  if(!prev) {
    r->next=l;    // insérer en tête de liste
    l=r;
  }
  else {
    r->next=curr;
    prev->next=r;
  }
  // soyons parano, vérifions aussi que la règle ajoutée n'est suffixe
  // d'aucune règle plus longue.
  sign("PARANOIA");
  for (;curr;curr=curr->next) {
    sign("tokens are curr: %s and r: %s. ",
	 TOKENAME(curr->tokens[(curr->length)-(r->length)-1]),
	 TOKENAME(r->clss));
    if (SrTable [curr->tokens[curr->length-r->length-1]] 
	        [r->clss] == SHIFT
	&& ruleIsSuffix(curr,r)) {
      sign("ERROR: conflict with rule %i of class %s\n",
	   curr->no,TOKENAME(curr->clss));
#ifdef __STOP_ON_ERRORS__
      error(RuleErrors[1]);
#else
      fprintf(stderr,RuleErrors[1]);
      anykey();
#endif
    }
    prev=curr;
    sign("°");
  }
  leave();
  return l;
}


//--------------------------------------------------------------
// Afficher UNE SEULE regle de production . . .
// Celle-ci consiste en un nombre fixé de constantes désignant 
// les lexemes composants, puis la routine semantique corres-
// -pondante.
void writeOneRule(FILE *f,ruleout *r)
{
  ushort i;
  enter(DBSUB | DBMISC,"Write One Rule");
  fprintf(f,"{{");
  for(i=r->length;i<RuleTrueMaxLength;i++) fprintf(f,"GC_VOID,");
  for(i=0;i<r->length;i++) 
    fprintf(f,"%s,",tokenName(r->tokens[i]));
  fprintf(f,"\b},");
  fprintf(f,"%s}",semRoutName(r));
  leave();
}

	    
//--------------------------------------------------------------
// trier les règles syntaxiques produisant chaque classe puis 
// écrire les fichier correspondant.
void WriteRulez(void)
{

  FILE *rulez;
  ushort i,j;            

  synrule *srule;

  // table contenant la position de la premiere regle pour chaque
  // "dernier symbole" possible
  int *first; //first[token]=index dans RulesTab
  int totalIndex;
  // table contenant le nombre de règles de production possible 
  // pour chaque "dernier symbole"
  //  ushort *length;

  enter(DBSUB,"Write Rulez");

  //---[1]-- Allocation de la mémoire pour la table -------------
  RulesTab=(ruleout **)calloc(sizeof(ruleout *),NbClass+NbSymbol);
  first=(int *)calloc(sizeof(int),NbClass+NbSymbol);
  sign("%i entries allocated for index\n",NbClass+NbSymbol);
  //  length=(ushort *)calloc(sizeof(ushort),NbClass+NbSymbol);

  //---[2]-- Construire les listes par dernier symbole ----------
  // Cette opération vérifie aussi les conditions imposées aux
  // règles de production (dans insertRule)
  for (i=1;i<NbClass;i++) {
    j=1;
    sign("Processing rules for class <%s>\n",TOKENAME(i));
    if (!Rulez[i]) 
      fprintf(stderr,"Warning: class <%s> has no production rules !!\a\n",
	      TOKENAME(i));
    else {
      synrule *tr=NULL,*ts;
      sign("reversing list...");
      while(Rulez[i]) {
	ts=Rulez[i]->next;
	Rulez[i]->next=tr;
	tr=Rulez[i];
	Rulez[i]=ts;
      }
      Rulez[i]=tr;
    }
    for (srule=Rulez[i];srule;srule=srule->next) {
      ushort lastoken=srule->tokens[srule->lenght-1];
      sign("last token=%s\n",TOKENAME(lastoken));
      if(ISSYMBOL(lastoken))
	lastoken=NbClass+(lastoken-SYMBOL);
      RulesTab[lastoken]=insertRule(RulesTab[lastoken],
				   mkRule(srule,i,j,NULL));
      j++;
      sign(".");
    }
  }
  sign("\n");
  sign("Creating H file for rulez\n");

  //---[3]-- Traduire les listes en fichier ".h" ----------------
  rulez=fopen("out/rule.h","w");
  fprintf(rulez,"/* File generated by PPP Team CompilerKit */\n");
  fprintf(rulez,"/* ------- Grammar Production Rules ----- */\n");
  fprintf(rulez,"#include \"grammar.h\"\n");
  fprintf(rulez,"#define RULEMAXLEN %i\n",RuleTrueMaxLength);
  fprintf(rulez,"struct rule {\n"
	  "\tenum grammar_symbol items[RULEMAXLEN];\n"
	  "\tvoid (*action)(void);\n"
	  "};\n");
  fprintf(rulez,"extern struct rule RulesTab[];\n");
  fprintf(rulez,"extern int RuleIdx[NBTOKENS+1];\n\n");
  sign("writing Semantics Routines Definitions");

    
  for (i=0;i<NbSymbol+NbClass;i++) {
    ruleout *curr;
    for(curr=RulesTab[i];curr;curr=curr->next) 
      fprintf(rulez,"void %s();\n",semRoutName(curr));
  }
  fclose(rulez);

  //---[4]-- Inscrire les règles dans le fichier "rule.c" --------
  // on profite de cette énumération pour construire un index sur
  // RuleTab qui sera écrit par la suite.
  sign("Creating C file for rulez\n");
  rulez=fopen("out/rule.c","w");
  fprintf(rulez,"/* File generated by PPP Team CompilerKit */\n");
  fprintf(rulez,"/* ------- Grammar Production Rules ----- */\n");
  fprintf(rulez,"struct rule RulesTab[]={\n\t");
  j=0; 
  totalIndex=0;
  sign("writing rules table");
  for (i=0;i<NbSymbol+NbClass;i++) {
    ruleout *curr;
    first[i]=totalIndex;
    // parcourir toutes les règles terminées par un même token.
    for(curr=RulesTab[i];curr;curr=curr->next) {
      if (j) fprintf(rulez,"\t,"); else j=1;
      writeOneRule(rulez,curr);
      fprintf(rulez,"\t\t // rule %i\n",totalIndex);
      totalIndex++;
      sign(".");
    }
    sign("o");
  }
  fprintf(rulez,"};\n");
  sign("ok\n");
  sign("writing rulestable index");
  // sortir l'index.
  fprintf(rulez,"\n\n int RuleIdx[NBTOKENS+1]={\n");
  for (i=0;i<NbClass;i++) {
    fprintf(rulez,"\t%i,\t\t // class %s\n",first[i],TOKENAME(i));
    sign(".");
  }
  sign("\n");
  for (i=SYMBOL;i<SYMBOL+NbSymbol;i++) {
    sign("%s:%i",TOKENAME(i),NbClass+i-SYMBOL);
    fprintf(rulez,"\t%i,\t\t // symbol %s\n",
	    first[NbClass+i-SYMBOL],
	    TOKENAME(i));
    sign(".");
  }
  fprintf(rulez,"\t%i\t\t // end of table\n};\n",totalIndex);
  sign("ok\n");

  fclose(rulez);
  leave();
}
