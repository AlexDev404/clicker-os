/*** names.c *******************************************************
 ** Gestion et construction de la "table de noms", i.e. d'une table*
 ** associant à chaque token un nom pour les fichiers de sortie    *
 **----------------------------------------------------------------*
 ** EX: à 'while' est associé GS_WHILE. à '(' GS_OPNPARENTH, etc.  *
 **----------------------------------------------------------------*
 ** NB: seuls les symboles terminaux nécessitent de tels noms ;-)  *
 **----------------------------------------------------------------*
 ** Initial Realease : february 2000 (?)                           *
 ** Last Change : PYPE -- 10-4-2000 - SemRoutName regular C idents.*
 **               PYPE -- 21-5-2000 - Names/Litteral hints (as .c) *
 ******************************************************************/
#include "global.h"
#include "avl.h"
#include "textfile.h"
#include "rulez.h"
#include "names.h"
#define FILENAMEMAXLEN 256

// arbre équilibré donnant, pour une chaîne de caractère représentant
// un symbole spécial (i.e. ':=') le nom interne correspondant
// (i.e. GS_AFFECT)
// -> clé=chaîne de caractères (au maximum IDMAXLEN)
// information: une autre chaîne de caractère (même taille max)
avlTree *symTree;         

// arbre donnant la liste des mots réservés. 
// (Cet arbre est utile également pour TRIER les mots avant de les
//  sortir dans le fichier out/keyword.h
avlTree *kwordTree;


// nombre de symboles "inconnus", c.à.d. ne figurant ni dans la 
// liste des symboles spéciaux (fichier .aux), ni dans la liste
// des mots réservés
int UnknownCount=0;


char nameHint[TERMSYMMAX];
ushort theNewId=0;

// en-tete pour les noms renvoyés par tokenName et symbolName
// Si le symbole renvoyé par une de ces fonctions doit etre conservé
// (i.e. s'il n'est pas juste destiné à un affichage immédiat), il 
// sera préférable de COPIER le contenu de la chaine renvoyée dans
// une variable "personnelle"
char UnknownSym[IDMAXLEN]="_UNKNOWN_SYMBOL_";
char ClassName[IDMAXLEN+4]="GC_";
char SymbolName[IDMAXLEN+4]="GS_";
char SemRoutName[IDMAXLEN+4]="SemRout_";

//------------------------------------------------------------------
// Ouvrir et charger le fichier contenant les "noms internes" des 
// symboles spéciaux
void initNames(void)
{
  FILE *aux;
  symData *temp;

  enter(DBSUB,"Init Names");
  aux=tkOpen(inputname,".aux");
  sign("building trees\n");
  symTree=newTree(sizeof(symData),0,IDMAXLEN,&cmpStr);
  kwordTree=newTree(sizeof(symData),0,IDMAXLEN,&cmpStr);

  sign("Reading auxiliary file\n");
  while (!feof(aux)) {
    if (tkSeek('\'')) {     // détecter le début d'un symbole.
      leave();
      tkClose();
      return;
    }
    temp=(symData *)calloc(sizeof(symData),1);
    tkExtract(temp->in,'\'',IDMAXLEN);
    tkFind('(');
    tkExtract(temp->out,')',IDMAXLEN);
    sign("symbol:%s\t name:%s",temp->in,temp->out);
    if(addRecord(symTree,temp)) error ("double define in aux file");
    sign("\n");
  }
  tkClose();
  leave();
}

//------------------------------------------------------------------
// vérifie si une chaîne de caractère est un "mot", c.à.d. si elle
// contient exlusivement des lettres
int isWord(char *w)
{
  for (;*w && isalpha(*w);w++);
  return !(*w);
}

//------------------------------------------------------------------
// Convertir une chaîne "externe" en une chaîne "interne".
// Les lettres sont passées en caractères majuscules
// les caractères qui ne sont ni des lettres ni des chiffres sont 
// remplacés par des UNDERSCORE.
char *upperCase(char *dst,char *src)
{
  int i;
#ifdef __UPPERCASE_ALLOC__
  char *d=(char *)calloc(1,strlen(src));
  char *dst=d;
#else
  char *d=dst;
#endif
  while (*src) {
    if (isalpha(*src)) *dst=toupper(*src);
    else if (isdigit(*src)) *dst=*src;
    else *dst='_';
    dst++;src++;
  }
  *dst='\0';
  return d;
}
//-------------------------------------------------------------
// Renvoyer le nom "interne" d'un symbole dont on donne le nume
// -ro d'identification.
char *tokenName(ushort tk)
{
  if (ISSYMBOL(tk)) {
    strcpy(&(SymbolName[3]),symbolName(TOKENAME(tk)));
    return SymbolName;
  }
  upperCase(&(ClassName[3]),TOKENAME(tk));
  return ClassName;
}

//-------------------------------------------------------------
// Renvoyer le nom d'une routine semantique correspondant a 
// une regle de production.
// format: SemRout_<nom de la classe produite>_<numéro de règle>
char *semRoutName(ruleout *r)
{
  char *c;
  strcpy(SemRoutName+8,TOKENAME(r->clss));
  sprintf(SemRoutName+8+strlen(TOKENAME(r->clss)),
	  "_%x",r->no);
  for (c=SemRoutName;*c;c++)
    if (!isalpha(*c) && !isdigit(*c)) *c='_';
  return SemRoutName;
}

//-------------------------------------------------------------
// Renvoyer le nom "interne" (i.e. tel qu'il apparaît ds le 
// compilateur) correspondant au nom "externe" (i.e. tel qu'il 
// est dans la grammaire) donné.
char *symbolName(char *s)
{
  char *out;
  avlNode *curr;
  enter(DBMISC,"Symbol Name");
  sign("lookup for %s",s);
  if (isWord(s)) {
    sign("keyword!");
    curr=findRec(kwordTree,s);
    out=((symData *)curr->data)->out;
  }
  else if(curr=findRec(symTree,s)) {
    sign("special symbol!");
    out=((symData *)curr->data)->out;
  }
  else {
    symData *temp; 
    sprintf(&(UnknownSym[16]),"%x",UnknownCount);
    UnknownCount++; 
    sign("unknown symbol #%i\n",UnknownCount);
    fprintf(stderr,"WARNING: no translation for %s!\n",s);
    fprintf(stderr,"default name %s\n",UnknownSym);
     
    temp=(symData *)calloc(sizeof(symData),1);
    strcpy(temp->in,s);
    strcpy(temp->out,UnknownSym);
    if(addRecord(symTree,temp)) error ("too much unknown symbols");

    out=UnknownSym;
  }
   
  leave();
  return out;
}

//--------------------------------------------------------------
// générer la liste des mots-clés de la grammaire.
// Les mots-clés sont placés dans un arbre (trié par ordre lexi-
// -cographique), puis on construit la liste de ces symboles
// pour le compilateur.
//--------------------------------------------------------------
// NB. En principe, il ne peut pas y avoir de redondance dans la
// liste des mots réservés (en entrée).
void listKeyWords(void)
{
  FILE *out;
  int i;
  symData *temp;
  avlNode *curr;
  
  enter(DBSUB,"listing Keywords");
  sign("* opening file\n");
  out=fopen("out/keyword.h","w");
  sign("* prolog...\n");
  fprintf(out,"/* File generated by PPP Team CompilerKit */\n");
  fprintf(out,"struct KeyWordEntry {"
	  "char *n;"
	  "ushort v;"
	  "};\n\n");
  fprintf(out,"/* ------- Keywords List -----------------*/\n");
  fprintf(out,"struct KeyWordEntry KeyWords[]={\n");
  sign("* sorting keywords");
  for (i=SYMBOL;i<SYMBOL+NbSymbol;i++) {
    if (isWord(TOKENAME(i))) {
      int j;
      sign("o");
      temp=(symData *)calloc(sizeof(symData),1);
      strcpy(temp->in,TOKENAME(i));
      upperCase(temp->out,temp->in);
      j=addRecord(kwordTree,temp);
      sign("%i",j);
    }
    else {sign(".");}
  }
  sign("\n");
  printTree(kwordTree);
  anykey();
  sign("* generating output file\n");
  i=0;
  for(curr=findBof(kwordTree);curr;curr=findNxt(kwordTree,curr)){
    if(i) fprintf(out,",\n");
    else i=1;
    fprintf(out,"  {\"%s\",GS_%s}",
	    ((symData *)(curr->data))->in,
	    ((symData *)(curr->data))->out);
    sign(".");
  }
  fprintf(out,"\n};\n");
  fclose(out);
  printTree(kwordTree);
  leave();
}
//--------------------------------------------------------------
// Ecrire le fichier énumérant les symboles de la grammaire.
void WriteEnum(void)
{
  FILE *out;
  char buffer[IDMAXLEN];
  ushort i,j;

  enter(DBSUB,"Enumerating grammar symbols/classes");
  sign("Writing the main (grammar.h) file\n");
  sign("* opening file\n");
  out=fopen("out/grammar.h","w");
  sign("* prolog...\n");
  fprintf(out,"/* File generated by PPP Team CompilerKit */\n");
  fprintf(out,"/* -- Grammar Symbols & Classes --        */\n");
  fprintf(out,"enum grammar_symbol {\n");
  sign("* enumerating classes");
  fprintf(out,"GC_VOID=0\t// symbolic void class\n");
  for (i=1;i<NbClass;i++) {
    fprintf(out,",GC_%s\n",upperCase(buffer,TOKENAME(i)));
    sign(".");
  }
  sign("\n* enumerating symbols");
  for (i=SYMBOL;i<SYMBOL+NbSymbol;i++) {
    fprintf(out,",GS_%s\n",symbolName(TOKENAME(i)));
    sign(".");
  }

  fprintf(out,"};\n\n");

  fprintf(out,"extern unsigned int litteralHint[];\n");
  fprintf(out,"extern unsigned int nameHint[];\n");

  fprintf(out,"#define NBCLASS %i\n",NbClass);
  fprintf(out,"#define NBSYMBOL %i\n",NbSymbol);
  fprintf(out,"#define NBTOKENS NBSYMBOL + NBCLASS\n");
  fprintf(out,"#define ISCLASS(x) (x>0 && x<NBCLASS)\n");
  fprintf(out,"#define ISSYMBOL(x) (x>=NBCLASS && x<NBTOKENS)\n");
  fclose(out);

  out=fopen("out/grammar.c","w");

  sign("\n* building LIT_HINT & NAME_HINT vektorz");
  fprintf(out,"unsigned int litteralHint[]={\n");
  for (i=0;i<NbSymbol;i+=32) {
    unsigned int toprint=0;
    unsigned int mask=1;
    for (j=0;j<32;j++) {
      if ((i+j)==(NbSymbol)) break;
      if (TermSym[i+j] && *(TermSym[i+j])=='!') {
	if (!strcmp(TermSym[i+j],"!NEWID"))
	  theNewId=i+j+SYMBOL;
	toprint+=mask;
      }
      mask=mask<<1;
      sign(".");
    }
    fprintf(out,"0x%x,",toprint);
    sign("o");
  }
  fprintf(out,"\b\n};\n");

  fprintf(out,"unsigned int nameHint[]={\n");
  for (i=0;i<NbSymbol;i+=32) {
    unsigned int toprint=0;
    unsigned int mask=1;
    for (j=0;j<32;j++) {
      if ((i+j)==(NbSymbol)) break;
      if (TermSym[i+j] && 
	  (*(TermSym[i+j])=='#' ||*(TermSym[i+j])=='%') && 
	  *(TermSym[i+j]+1) &&
	  (i+j!=0)
	  ) {
	toprint+=mask;
	nameHint[i+j]=1;
      }
      mask=mask<<1;
      sign(".");
    }
    fprintf(out,"0x%x,",toprint);
    sign("o");
  }
  fprintf(out,"\b\n};\n");



  sign("Writing Debugging extra informations");
  sign("* opening file\n");
  out=fopen("out/debugram.h","w");
  fprintf(out,"/* File generated by PPP Team CompilerKit */\n");
  fprintf(out,"/* -- Grammar Symbols & Classes --        */\n");
  fprintf(out,"/* Include this file for 'readables' names*/\n");
  fprintf(out,"extern char* TokenName[];\n");
  out=fopen("out/debugram.c","w");
  sign("* prolog...\n");
  fprintf(out,"/* File generated by PPP Team CompilerKit */\n");
  fprintf(out,"/* -- Grammar Symbols & Classes --        */\n");
  fprintf(out,"/* Include this file for 'readables' names*/\n");
  fprintf(out,"char* TokenName[]={\n");
  sign("* enumerating classes");
  fprintf(out,"\"<no class>\"\t\n");
  for (i=1;i<NbClass;i++) {
    fprintf(out,"\t,\"%s\"\n",TOKENAME(i));
    sign(".");
  }
  sign("\n* enumerating symbols");
  for (i=SYMBOL;i<SYMBOL+NbSymbol;i++) {
    fprintf(out,"\t,\"%s\"\n",TOKENAME(i));
    sign(".");
  }
  fprintf(out,"};\n\n");
  fclose(out);

  leave();
}

