/*******************************************************************
 ** Context Subsystem.                                            **
 **---------------------------------------------------------------**
 ** Les contextes sont des tables permettant de retenir certaines **
 **  informations … propos de SYMBOLES. Ces tables peuvent ˆtre   **
 ** EMPILEES ou DEPILEES pour refleter des variations du contexte **
 **de travail du compilateur                           .          **
 **---------------------------------------------------------------**
 ** Initial release : march 2000                                  ** 
 ** Last Change : PYPE -- 06-04-00 : specifers stacking           **
 **                       21-05-00 : init & list specifiers       **
 **                       02-06-00 : local specifier.             **
 ** Last Debug  : -none-                                          **
 ******************************************************************/
#include "global.h"

extern int identPresent;
extern int input;

ctxFrame *ctxStack=NULL;    // pile de contextes.
ctxSpecifier *TheNullSpecs=NULL;

memObj *nodeAlloc=NULL;     // alloueur pour les noeuds.
memObj *infoAlloc=NULL;     // alloueur pour les infos.
memObj *specAlloc=NULL;     // alloueur pour les specifiers


char *SymbolTypeNames[]={
  "#no type#","#integer#","#boolean#","#zstring#","#gobject#",
  "#gobjset#","#gwindow#","#function"
};

char *SymbolClassNames[]={
  "[no class]","[ObjClass]","[CallBack]","[Constant]",
  "[Property]","[Register]","[Cmponent]","[In-event]","[Outevent]",
  "[fctparam]","[variable]","[fctretvl]"
};

// Initialisation des objets-m‚moire.
void ctxInit (void)
{
  enter(DBCTX,"Context::init()");
  sign("Building Memory Objects");
  nodeAlloc=newMemObj(sizeof(symnode),BOXSIZE);
  infoAlloc=newMemObj(sizeof(symnfo),BOXSIZE);
  specAlloc=newMemObj(sizeof(ctxSpecifier),BOXSIZE);
  sign("Building Top Level");
  TheNullSpecs=ctxMakeSpec(SF_NONE);
  ctxPush("TopLevel",ctxMakeSpec(SF_MODE,CLASS),ctxNew());
  leave();
}

// construire un nouveau SPECIFIER. Les champs non-sp‚cifi‚s sont
// remplis avec la valeur symbolique 'void' correspondante.
// Ceci permet d'‚viter d'avoir … remonter dans la chaŒne … la 
// recherche d'un attribut.
ctxSpecifier *ctxMakeSpec(ctxSpecFlags present,...)
{
  ctxSpecifier *me;
  va_list p;

  enter (DBCTX,"Specifer::Specifier()");
  va_start(p,present);
  sign("allocating...\n");
  me=(ctxSpecifier *)mallB(specAlloc);
  sign("initializing: ");
  me->present=present;
  sign("flags - ");
  if (present & SF_MODE) me->mode=va_arg(p,ctxMode);
  else me->mode=0;
  sign("mode - ");
  if (present & SF_CLSS) me->DefClass=va_arg(p,symclss);
  else me->DefClass=SC_VOID;
  sign("class - ");
  if (present & SF_TYPE) me->DefType=va_arg(p,symtype);
  else me->DefType=ST_VOID;
  sign("type -");
  if (present & SF_INIT) me->initMode=va_arg(p,initFlag);
  sign("init -");
  if (present & SF_LIST) me->list=(symlist **)va_arg(p,symlist **);
  else me->list=NULL;
  sign("list -");
  if (present & SF_MODL) {
    me->Model=(declmod *)va_arg(p,declmod *);
    if (me->Model) {
      // sign("%x . %x . %x ",me->Model->decl,me->Model->init,me->Model->comb);
      /*
      sign("models: %x decl[%s] - init[%s] - comb[%s]\n",
	   me->Model,me->Model->decl,me->Model->init,me->Model->comb);*/

    }
  }
  else me->Model=NULL;
  sign("modl -");
  if (present & SF_NAME) me->name=va_arg(p,nameFlag);
  else me->name=SF_NONAME;
  me->next=NULL;
  leave();
  return me;
}

// demander si un flag a ‚t‚ sp‚cifi‚ ou non.
int ctxSpecified(ctxSpecFlags what)
{
  ctxSpecifier *it=ctxReadSpec();
  if (it) {
    //    sign("%b\n",it->present & what,"specifed","not specified");
    return (it->present & what);
  }
  else
    sign("nothing specified");
  return 0;
}

// lire une information des specifiers
int ctxSpec(ctxSpecFlags what)
{
  ctxSpecifier *it=ctxReadSpec();
  if (it)
    switch(what) {
    case SF_MODE: return it->mode;
    case SF_CLSS: return it->DefClass;
    case SF_TYPE: return it->DefType;
    case SF_INIT: return it->initMode;
    case SF_LIST: return (int) it->list;
    case SF_MODL: return (int) it->Model;
    case SF_NAME: return it->name;
    default: return 0;
    }
}
// construire un nouveau SPECIFIER … partir du SPECIFIER actuel.
// Les champs non-sp‚cifi‚s sont repris dans ctxReadSpec.
ctxSpecifier *ctxExtendSpec(ctxSpecFlags present,...)
{
  ctxSpecifier *me;
  va_list p;

  enter (DBCTX,"Specifier::extend()");
  va_start(p,present);
  sign("allocating...\n");
  me=(ctxSpecifier *)mallB(specAlloc);
  me->present=present | (ctxReadSpec()->present);
  me->mode=(present & SF_MODE)?
    va_arg(p,ctxMode):
    ctxReadSpec()->mode;
  me->DefClass=(present & SF_CLSS)?
    va_arg(p,symclss):
    ctxReadSpec()->DefClass;
  me->DefType=(present & SF_TYPE)?
    va_arg(p,symtype):
    ctxReadSpec()->DefType;
  me->initMode=(present & SF_INIT)?
    va_arg(p,initFlag):
    ctxReadSpec()->initMode;
  me->list=(present & SF_LIST)?
    (symlist **)va_arg(p,symlist**):
    ctxReadSpec()->list;
  me->Model=(present & SF_MODL)?
    (declmod *)va_arg(p,declmod*):
    ctxReadSpec()->Model;
  me->next=NULL;
  leave();
  return me;
}
  
// Ajouter un SPECIFIER en tˆte de liste du frame courant.
void ctxPushSpec(ctxSpecifier *spec)
{
  enter(DBCTX,"Specifer::push()");
  spec->next=ctxReadSpec();
  ctxStack->spec=spec;
  if (identPresent) input=traiteIdent();
  context2html("dbug/ctxFind.html","specifiers pushed");
  leave();
}

// R‚cup‚rer le SPECIFIER pr‚c‚dent.
void ctxPopSpec(void)
{
  ctxSpecifier *t;
  enter(DBCTX,"Specifier::pop()");
  if(!ctxReadSpec()) error("Panic: Empty SpecList");
  t=ctxReadSpec()->next;
  freeB(specAlloc,ctxReadSpec());
  ctxStack->spec=t;
  if (identPresent) input=traiteIdent();
  context2html("dbug/ctxFind.html","specifiers popped");
  leave();
}


// Destructeur, devrait ˆtre peu utilis‚, sauf si on utilise
// un specifier sans le mettre sur la pile.
void ctxKillSpec(ctxSpecifier *s)
{
  enter(DBCTX,"Specifier::~Specifier");
  if (s && s->next) ctxKillSpec(s->next);
  else if(s) freeB(specAlloc,s);
  leave();
}

// cr‚er une frame vide.
avlTree* ctxNew(void)
{
  avlTree *me;
  enter(DBCTX,"Creating Empty Frame");
  me=newTree(sizeof(symnode),0,SYMBOLMAXLEN,cmpStr);
  sign("Tree created: base @%x\n",me);
  leave();
  return me;
}

// empiler un nouveau frame. Le frame est construit … partir
// d'un nom, d'un specifiers (‚ventuellement nul) et d'un 
void ctxPush(char *name, ctxSpecifier *spec, avlTree *syms)
{
  ctxFrame *newframe;
  enter(DBCTX,"ctxFrame::push");
  newframe=(ctxFrame *)palloc(sizeof(ctxFrame),1);
  sign("new frame: %s\n",name);
  newframe->name=name;
  newframe->spec=spec;
  newframe->syms=syms;
  newframe->next=ctxStack;
  sign("inserting...\n");
  ctxStack=newframe;
  if (identPresent) input=traiteIdent();
  context2html("dbug/ctxFind.html","new context on top");
  leave();
}

// d‚piler le frame de tˆte. Ceci revoie son arbre de symboles.
// Pour ‚viter des problŠmes, on signale une erreur si on tente
// de d‚piler le TopLevel.
avlTree *ctxPop(void)
{
  avlTree *t;
  ctxFrame *f;
  enter (DBCTX,"ctxFrame::pop");
  if (!ctxStack) error ("PANIC: Empty context stack!");
  if (!strcmp(ctxName(),"Top Level")) 
    error("PANIC: Attempt to pop the Top Level frame");
  sign("Popping %s\n",ctxName());
  t=ctxStack->syms;
  f=ctxStack->next;
  cfree(ctxStack);
  ctxStack=f;
  if (identPresent) input=traiteIdent();
  context2html("dbug/ctxFind.html","context removed");
  leave();
  return t;
}

//-------------------------------------------------------------------
// balayer un arbre de symboles et renvoyer les infos sur le premier
// symbole satisfaisant le critŠre d‚crit par les specifiers.
//
// si first==0, on reprend la recherche l… ou on l'avait laiss‚e la
// derniŠre fois. 
symnode *ctxSeekFrame(ctxSpecifier *spec,avlTree *symbols, int first)
{
  avlNode *temp;
  symnode *result;
  
  if (!symbols) return NULL;
  enter(DBCTX,"ctx::seekFrame");
    
  if(first) {
    temp=findBof(symbols);
    symbols->lastseen=temp;
    sign("rewind tree\n");
  }
  else temp=findNxt(symbols,symbols->lastseen);

  while(temp){
    sign("O%x",temp->data);
    result=(symnode*)temp->data;
    if ((spec->present & SF_TYPE) && spec->DefType!=result->info->type) {
      temp=findNxt(symbols,temp);
      continue;
    }
    sign("o");
    if ((spec->present & SF_CLSS) && spec->DefClass!=result->info->clss) {
      temp=findNxt(symbols,temp);
      continue;
    }
    sign(".");
    break;
  }
  sign("%b\n",temp,"data found","end of tree");
  if (!temp) result=NULL;
  sign("result: %x\n",result);
  leave();
  return result;
}

// effectuer une recherche dans la pile de contextes.
symnode *ctxFind(char *name)
{
  ctxFrame *work;
  avlNode *found=NULL;

  enter(DBCTX,"Searching symbol");
  context2html("dbug/ctxFind.html","state before searching");
  sign("searching for %s",name);
  if (ctxSpecified(SF_LOCL)) {
    sign(" restricted to the local frame!\n");
    if (ctxStack->syms) {
      found=findRec(ctxStack->syms,name);
      if (found==ctxStack->syms->nulNode) found=NULL;
    } 
  } else {
    for (work=ctxStack;work && !found; work=work->next) {
      sign(".");
      if (work->syms) {
	found=findRec(work->syms,name);
	if (found==work->syms->nulNode) found=NULL;
      }
    }
  }
  sign("searched symbol %bfound",found,"","not ");
  
  leave();
  if (found)
    return (symnode *)(found->data);
  else
    return NULL;
}
  
// ajouter une information dans le frame de tˆte de pile.
symnode *ctxInsert(char *name, symnfo *info)
{
  symnode *node;
  
  enter(DBCTX,"Inserting symbol");
  sign("insert symbol %s in frame %s\n",name,ctxName());
  sign("* allocating\n");
  node=(symnode *)mallB(nodeAlloc);
  sign("* copying name\n");
  strncpy(node->name,name,SYMBOLMAXLEN-1);
  sign("* setting infos\n");
  node->info=info;
  sign("* adding into %s namespace (%x)\n",ctxName(),ctxStack->syms);
  if (addRecord(ctxStack->syms,node)==-1) {
    sign("Trouble while adding %s in table %s",name,ctxName());
    error("unexpected error with AVL module");
  }
  sign("done");
  context2html("dbug/ctxFind.html","state after insertion");
  leave();
  return node;
}


void printSymbolInfo(symnfo *me,char *pname)
{
  if (me) {
    sign("+---- symbol informations ----+\n");
    sign("| name:  %s \n",pname);
    sign("| class: %s \n",SymbolClassNames[me->clss]);
    sign("| type:  %s \n",SymbolTypeNames[me->type]);
    sign("| value: %x \n",me->defval);
    sign("+-----------------------------+\n");
  } else{ 
    sign("+---- symbol informations ----+\n");
    sign("| unbound symbol %s\n",pname);
    sign("+-----------------------------+\n");
  }
};

// Construire des informations … propos d'un symbole.
// Appels:
// mSI(#OBJ|#WIN,%CLASS,<avlTree>) 
// mSI(#ANY,%INEVT|%OUTEVT,<symList>)
// mSI(#OBJ|#WIN,%CONST|%REG|%PROP|%VAR,<default>,<class>)
// mSI(#ANY,%CONST|REG|%PROP|%VAR,<default>)
// mSI(#OBJ,%COMP,<class>)
// mSI(#FCT,%COMP,<avlTree>,<symList>)
// mSI(#FCT,%CALL,<symList>)
// mSI(#ANY,%RETVAL|%PARAM)
symnfo *makeSymbolInfo(symtype type,symclss clss,...)
{
  symnfo *me;
  va_list extra;

  enter(DBCTX,"makeSymbolInfo");
  va_start(extra,clss);
  me=(symnfo *)mallB(infoAlloc);
  me->type=type;
  me->clss=clss;
  switch(clss) {
    // -- le symbole d‚note une classe d'objet. Les paramŠtres suppl‚mentaire
    // d‚termine la position de la TABLE DE SYMBOLE associ‚e … cet objet.
  case SC_CLASS:
    if (type!=ST_OBJ && type!=ST_WIN) 
      error("Invalid type %s for class!",SymbolTypeNames[me->type]);
    me->extra.symbols=(avlTree *)va_arg(extra,avlTree *);
    break;
    // -- le symbole d‚note un ‚vŠnement entrant ou sortant 
    // On doit retenir un "protocole d'appel, c.….d. un ensemble
    // ORDONNE d'identificateurs.
  case SC_INEVT:
  case SC_OUTEVT:
    me->extra.fctextra.params=(symlist *)va_arg(extra,symlist *);
    break;
    // -- le symbole d‚note une propri‚t‚ ou un registre. Le paramŠtre 
    // suppl‚mentaire donne la valeur initiale de cette propri‚t‚.
  case SC_CONSTANT:
  case SC_REG:
  case SC_PROP:
  case SC_VAR:
    me->defval=(void *)va_arg(extra,void *);
    if (me->type!=ST_OBJ && me->type!=ST_WIN) break;

    // le symbole d‚note un composant d'un objet. On passe en extra un pointeur
    // vers les informations concernant sa classe. 
    // ! COMPONENT servira aussi pour les fonctions locales...
  case SC_COMPONENT:
    if (me->type==ST_OBJ) 
      me->extra.clss=(symnode *)va_arg(extra,symnode *);
    else if (me->type==ST_FCT) {
      me->extra.fctextra.symbols=(avlTree *)va_arg(extra,avlTree *);
      me->extra.fctextra.params=(symlist *)va_arg(extra,symlist *);
    }
    else error("Invalid type %s for component!",SymbolTypeNames[me->type]);
    break;
  case SC_CALLBACK:
    if (me->type!=ST_FCT)
      error ("Invalid type %s for callback!",SymbolTypeNames[me->type]);
  case SC_RETVAL:
  case SC_PARAM:
    break;

  default:
    error("Attempt to register a symbol with unknown class.");
  }
  leave();
  return me;
}


#ifndef __USE_MACROS__

/* lire les Specifiers actuels */
ctxSpecifier *ctxReadSpec()
{
  enter(DBCTX|DBMISC,"ctx::ReadSpec");
  if (ctxStack) {
    leave();
    return ctxStack->spec;
  }
  sign("WARNING: attempt to get specifier of NULL frame!");
  leave();
  return NULL;
}

/* lire le frame actuel */
ctxFrame *ctxTop()
{
  enter(DBCTX|DBMISC,"ctx::Top");
  leave();
  return ctxStack;
}

ctxMode ctxGetMode()
{
  ctxSpecifier *t;
  enter(DBCTX|DBMISC,"ctx::GetMode");
  if ((t=ctxReadSpec()) && (t->present & SF_MODE)) {
    sign("mode is %b\n",t->mode,"class","type");
    leave();
    return t->mode;
  }
  sign("PANIC: no specifier!\n");
  leave();
  return -1;
}
  


/* lire le nom du frame actuel */
char *ctxName()
{
  enter(DBCTX|DBMISC,"ctx::Name");
  if (ctxStack) {
    sign ("%s",ctxStack->name);
    leave();
    return ctxStack->name;
  }
  sign ("PANIC: Empty context stack\n");
  leave();
  return "PANIC: Empty context stack";
}

#endif
     


