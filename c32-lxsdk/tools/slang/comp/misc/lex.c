/* last debug : pype : 16-06-00 : type conversion in traiteIdent */
/* last change: pype : 17-06-00 : invalid character @ iEOF       */
#include "input.h"
#include "global.h"
#include "lex.h"
#include "keyword.h" /* d‚finition des mots-cl‚s */
#include "dfadta.h"  /* automate … ‚tats finis */

ushort *DFAOffs;  /* debut de chaque etat ds table compressee */
symnode *lexInfo;

/* PYPE ADDS -> */
extern char bufStart[];
int identPresent=0;
/* <- PYPE ENDS */

/* --------------------------------------------------- */
/* initialise l'analyseur lexical. Cree un vecteur     */
/* contenant offset de depart de chaque etat           */
/* --------------------------------------------------- */
void initLex()
{
  int i=0,j=0;

  enter(DBLEX,"initLex");
  DFAOffs=(unsigned short *)malloc(sizeof(short)*(DFASTATES+1));
  while (i<sizeof(DFADta)/sizeof(struct scanDFA)) {
    if (DFADta[i].offs==0) DFAOffs[j++]=i;
    i++;
  }
  DFAOffs[j]=i;   /* fin des donnees */
  leave();
}

/* --------------------------------------------------- */
/* transition de l'etat from vers l'etat suggere par to*/
/* l'intervalle de recherche etant generallement petit,*/
/* on n'utilise pas de recherche dichotomique          */
/* --------------------------------------------------- */
unsigned short getNext(ushort from,char to)
{
  ushort cur,max;  /* intervalle ferme couvrant etat from ds table */
  
  enter(DBLEX|DBMISC,"getNext");
  cur=DFAOffs[from]; 
  max=DFAOffs[from+1]-1;
  
  while (cur<max && DFADta[cur+1].offs<=to) cur++;
  return intleave(DFADta[cur].state);
}

/* =================================================== */
/* routine d'aides fournie destinees a etre utilisees  */
/* dans les macros pour obtenir des informations       */
/* compplementaire sur le lexeme courant               */
/* =================================================== */

/* --    renvoit nombre entier associe au lexeme    -- */
int lexNumber() {
  int toRet;
  enter(DBLEX|DBMISC,"lexNumber");
  lexTerm();
  toRet=atoi(lexStart);
  lexUnTerm();
  return intleave(toRet);
}

/* --         idem mais renvoit un double           -- */
double lexDoubleNumber() {
  double toRet;
  enter(DBLEX|DBMISC,"lexDoubleNumber");
  lexTerm();
  toRet=atof(lexStart);
  lexUnTerm();
  leave();
  return toRet;
}

/* --       renvoit chaine associe au lexeme         -- */
/* rem: on alloue un nouvel espace memoire pour cont la */
/* chaine de caractere                                  */
char *getLex() {
  char *toRet=NULL;

  enter(DBLEX,"getLex");
  lexTerm();
  sign("calloc (lenght of %ac = %x)\n",16,lexStart,strlen(lexStart));
  toRet=(char *)palloc(strlen(lexStart)+1,1);
  sign("got %x\n",toRet);
  if (!toRet) fatal("got a NULL pointer from calloc");
  sign("copying %s to %x\n",lexStart,toRet);
  strcpy(toRet,lexStart);
  sign("unterm\n");
  lexUnTerm();
  sign("done\n");
  leave();
  return toRet;
}



/* --    routine de gestion des identificateurs    -- */
int traiteIdent() {
  int i=0;

  //  ctxSpecifier *tempspec;
  enter (DBLEX,"lex::traiteIdent");
  identPresent=1;
  lexTerm();

  /* est-ce un mot cle.... */
  sign("looking the keywords table");
  while (i<(sizeof(KeyWords)/sizeof(struct KeyWordEntry))) {
    sign(".");
    if (!strcmp(KeyWords[i].n,lexStart)) {
      lexUnTerm();
      leave();
      return KeyWords[i].v;
    }
    i++;
  }
  sign("testing for known identifiers\n");
  /* est-ce un id connu? */
  lexInfo=ctxFind(lexStart);
  if (lexInfo) {
#ifdef __TYPED_LANGUAGE__
    switch (ctxGetMode()) {
    case TYPE:
      sign("known id of type %i",lexInfo->info->type);
      lexUnTerm();
      leave();
      return typeConverter[lexInfo->info->type];
      break;
      
    case CLASS: 
      sign("known id of class %s",SymbolClassNames[lexInfo->info->clss]);
      lexUnTerm();
      leave();
      return classConverter[lexInfo->info->clss];
      break;
      
    default:
      sign("whoops\n");
      break;
    } 
#endif
  }

  sign("unrecognized!\n");
  /* sinon newId  (return GS_NEWID) */
  lexUnTerm();
  leave();
  return GS_NEWID;
  
}

 
symnode *lexGetInfo()
{
  return lexInfo;
}



/* --------------------------------------------------- */
/* extrait un lexeme du fichier en entree....          */
/* on utilise l'automate deterministe genere par LEX   */
/* compresse par l'outil cree                          */
/* yy_nxt contient les donnees de l'automate           */
/* yy_accept contient la liste des etats accepteur     */
/* --------------------------------------------------- */
int scan()
{
  ushort curState;    /* etat actuel            */
  static int c=0;     /* caractere extrait...   */
  int lastAccept;     /* dernier etat accepteur */

  enter(DBLEX,"scan");
  /* PYPE ADDS -> */
  identPresent=0;
  lineNo+=incrementLineNo;
  incrementLineNo=0;
  /* <- PYPE ENDS */
  while (1) {
    lastAccept=0;curState=1;
     
    /* debut lexeme courant devient position courante */
    moveStart();
    
    if (iEof()) return intleave(GS_END_OF_INPUT);  /* EOF */
    
    while (curState>0 && c!=-1) {
      c=advance();
      curState=getNext(curState,c);
      
      /* on a un etat accepteur. sauvons-le & ajustons la fin du lexeme */
      if (curState>0 && yy_accept[curState]) {   
	lastAccept=yy_accept[curState];
	moveEnd();
      } 
    }
    //  printf("lastacept: %i %i\n",lastAccept,yy_accept[-curState]);
    /* ignorons les caracteres n'appartenant pas au lexeme */
    pushBack(pos-lexEnd);
    
   
    switch (lastAccept) {
#include "todo.h"     /* fichier genere par aux2lex */
    default:{
      char buf[4];
      sign("unknown");
      if (!iEof()) {
	sign("%ac[%ac]\n",bufStart-lexStart+1,bufStart,
	     lexEnd-lexStart+1,lexStart);
	sprintf(buf,"%i",*(lexStart));
	compMoreError("invalid character",buf,NULL);
      }
    }
    }
  }
}


extern int input;

int function_starts() {
  enter(DBLEX,"function starts ?");
  return intleave(input==GS_OPNPARENTH);
}

eatup_function(int pcount){
  enter(DBLEX,"eatup function...");
  eatup_parentheses(pcount);
  eatup_function_body();
  input=scan();
  leave();
}

eatup_parentheses(int pcount)
{
  /*  int pcount=1;
      int c=' ';
      while(c!=-1 && c!='(') c=advance();
      if (iEof())
      error("expected '(' not found");
  */
  while (pcount) {
    switch(advance()) {
    case '(': pcount++;
      sign("(");
      break;
    case ')': pcount--;
      sign(")");
      break;
    case '\n': incrementLineNo++;
      break;
    case -1:
      compError("unbalanced parentheses");
    }
  }
  moveStart();
  moveEnd();
}

eatup_function_body()
{  
  int pcount=1;
  int c=' ';
  while(c!=-1 && c!='{' && c!=';') c=advance();
  if (iEof()) {
    compError("expected '{' not found");
    exit(-1);
  }
  if (c==';') {
    moveStart(); moveEnd();
    return;
  }
  while (pcount) {
    switch(advance()) {
    case '{': pcount++;
      sign("{");
      break;
    case '}': pcount--;
      sign("}");
      break;
    case '\n': incrementLineNo++;
      break;
    case -1:
      compError("unbalanced round-braces");
      exit(-1);
    }
    moveStart();
    moveEnd();
  }
}

eatup_comment()
{
  char x=0;
  char exitt=0;
  sign("eating up comment");
  while (!exitt) {
    switch(advance()) {
    case -1:
      compError("unterminated comment");
    case '*':
      x=1;break;
    case '/':
      if(x) exitt=1;
      break;
    default:
      x=0;
      break;
    }
    moveStart();
    moveEnd();
  }
}

eatup_line()
{
  char c;
  sign("eating up single line");
  while ((c=advance())!='\n') {
    if (c==-1) break;
    moveStart();
    moveEnd();
  }
}

eatup_instruction()
{
  char c;
  sign("eating up C-instruction");
  while ((c=advance())!=';') {
    if (c==-1) break;
    moveStart();
    moveEnd();
  }
}
