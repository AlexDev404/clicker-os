/**************************************************************************
 ** Tools for semantic routines                                          **
 ** Warning: this file is GUIDL-specific                                 **
 **----------------------------------------------------------------------**
 ** initial release: Pype : 02-06-00                                     **
 ** last change: pype10-06: support fct_call for getExprType.            **
 **              pype19-06: changed access to PROBE                      **
 ** Last debug:  pype10-06: potential memory leak with makeSpecifier     **
 **************************************************************************/

#include "global.h"
#include "lex.h"
int errorCount=0;
extern int lineNo;
extern fileslist *toCompile;
char* errorLastContext=NULL;
fileslist *errorLastFile=NULL;
//----------------------------------------------------------------------
// affiche une erreur secondaire (i.e. qui n'empèche pas de continuer)
void compError(char *text)
{
  char *lextxt=getLex();
  if (toCompile!=errorLastFile) {
    fprintf(stderr,"in file %s:\n",toCompile->filename);
    errorLastFile=toCompile;
  }
  if (ctxName()!=errorLastContext) {
    fprintf(stderr,"at %s,\n",ctxName());
    errorLastContext=ctxName();
  }
  fprintf(stderr,"  on line %i: error near %s: ",
	  lineNo,TokenName[stkRef(0)->token]);
  fprintf(stderr,"%s\n",text);
  
  errorCount++;
}
//----------------------------------------------------------------------
// affiche une erreur secondaire (i.e. qui n'empèche pas de continuer)
void compWarning(char *text)
{
  char *lextxt=getLex();
 if (toCompile!=errorLastFile) {
    fprintf(stderr,"in file %s:\n",toCompile->filename);
    errorLastFile=toCompile;
  }
  if (ctxName()!=errorLastContext) {
    fprintf(stderr,"at %s,\n",ctxName());
    errorLastContext=ctxName();
  }
  fprintf(stderr,"  on line %i : Warning ",lineNo);
  fprintf(stderr,"%s\n",text);
}


//----------------------------------------------------------------------
// Afficher une erreur (plus éventuellement d'autres informations)
void compMoreError(char *text,...)
{
  va_list more;
  char *txt;
  char *lextxt=getLex();
   if (toCompile!=errorLastFile) {
    fprintf(stderr,"in file %s:\n",toCompile->filename);
    errorLastFile=toCompile;
  }
  if (ctxName()!=errorLastContext) {
    fprintf(stderr,"at %s,\n",ctxName());
    errorLastContext=ctxName();
  }

  va_start(more,text);

  fprintf(stderr,"  error on line %i near token %s:\n\t",
	  lineNo,TokenName[stkRef(0)->token]);
  fprintf(stderr,"%s",text);

  for (txt=(char*)va_arg(more,char*);txt;txt=(char*)va_arg(more,char*)) {
    sign("%x",txt);
    fprintf(stderr," %s",txt);
  }
  fprintf(stderr,"\n");
  
  errorCount++;
}

//----------------------------------------------------------------------
// construire une cellules pour une liste de symboles (symlist)
symlist *mkSymListItem(symnode *node,symlist *next)
{
  symlist *me=(symlist*)palloc(sizeof(symlist),1);
  me->node=node;
  me->next=next;
}
  
//----------------------------------------------------------------------
// construire un symbole correspondant à une DECLARATION, c.à.d. de type
// #int, #bool, #str ou #objset. Cet objet n'est pas initialisé.
// on demande le NOM du symbole ainsi que son TYPE.
// la CLASSE est récupérée dans les specifiers.
//----------------------------------------------------------------------
// ATTENTION: Cette fonction ne convient pas pour construire des symbo-
// -les identifiant des composants, des classes ou des fonctions/events
symnode *declareSymbol(char *name, symtype type)
{
  symclss clss;   // classe de l'objet
  symnfo *info;
  symnode *node;
  
  enter(DBSUB,"declareSymbol");

  //----[1]--> Récupérer la classe des specifiers <---------------------
  sign("* retrieving class...");
  clss=ctxSpecified(SF_CLSS)?ctxSpec(SF_CLSS):SC_VOID;
  sign("%s\n",SymbolClassNames[clss]);
  //----[2]--> construire les informations pour l'identificateur <------
  sign("* making informations...");
  info=makeSymbolInfo(type,clss,NULL,NULL);
  sign("done\n");
  sign("* inserting...");
  node=ctxInsert(name,info);
  sign("done\n");
  //----[3]--> Si demandé, ajouter dans la liste <----------------------
  if(ctxSpecified(SF_LIST)) {
    sign("adding to symbol list...");
    *((symlist **)ctxSpec(SF_LIST))=
      mkSymListItem(ctxFind(name),*((symlist **)ctxSpec(SF_LIST)));
    sign("done\n");
  }
  leave();
  return node;
}

//--------------------------------------------------------------------
// Obtenir le type d'une expression .
// Plusieurs cas sont à envisager selon le style d'expression que
// l'on a eu (directe, sonde, appel de fonction...)
#ifdef __TYPED_LANGUAGE__
symtype getExprType(tt_node *from)
{
  symtype result;
  enter(DBSUB,"getExprType");
  sign("checking... ");
  tree2html("dbug/rvalue.html","getExprType parameter",from);
  // vérifier que le noeud correspond bien à une expression
  if(!from || from->token!=GC_EXPRESSION) {
    sign("WARNING: given node is not an expression!");
    leave();
    return ST_VOID;
  }
  
  sign("going down to heir... ");
  from=from->heir; if (!from) return intleave(ST_VOID);
  sign("ok\n");

  // analyse des cas de base (le type de l'expression est explicite)
  switch(from->token) {
  case GC_INT_EXPR:
    result=ST_INT; break;
  case GC_BOOL_EXPR:
    result=ST_BOOL; break;
  case GC_STR_EXPR:
    result=ST_STR; break;
  case GC_BUILD_BLOC:
  case GS_OBJSET_TYP:
    result=ST_SET; break;

    // l'expression est une "sonde" d'un objet. Il faut alors 
    // rechercher la classe de cet objet pour trouver les informations
    // sur sa fonction-sonde (identifiée par ?).
    // On procède ensuite de la même manière qu'avec une fonction.
  case GC_OBJECT_PROBE: {
    symnode *object;  // informations sur l'objet sondé
    symnode *class;   // informations sur sa classe
    symnode *value;   // informations sur sa fonction-sonde
    ctxSpecifier *temp;

    sign("retrieving type of an object-probe expression\n");
    object=from->heir->info.symbol;
    if (!object) error("No object found!");
    sign("object's name is %s\n",object->name);
    class=object->info->extra.clss;
    sign("object's class is %s",class->name);

    // on suppose que le symbole ? est réservé pour le PROBER de l'objet
    // et on pousse un nouveau contexte pour la recherche (dans la table
    // de la classe uniquement.
    ctxPush("getExprType",
	    ctxMakeSpec(SF_LOCL),
	    class->info->extra.symbols);
    value=ctxFind("?");
    if (!value) compMoreError("This object has no prober: ",object->name,0);
    sign("got the prober, trying to get return value...");
    /*
      if (value->info->type!=ST_FCT) 
      compMoreError("Prober for this object is not a function: ",
      object->name,0);  
      
      // même coup, mais dans la fonction du prober, pour retrouver le
      // type de retour.
      value=ctxSeekFrame(temp=ctxMakeSpec(SF_CLSS,SC_RETVAL),
      value->info->extra.fctextra.symbols,1);
      sign("got the return value\n");
    */
    ctxPop();
    result=value->info->type;
    /* ctxKillSpec(temp); */
    break;
  }

  // l'expression est un appel de fonction. On va rechercher dans les 
  // variables déclarées pour cette fonction après le type de retour, 
  // c.à.d. de classe SC_RETVAL.
  case GC_FUNCTION_CALL:{
    symnode *function; // informations concernant la fonction.
    
    sign("checking function symbol's validity\n");
    while (from && from->type!=TT_NAME) from=from->heir;
    tree2html("dbug/rvalue.html","getExprType: name of the requested function",from);
    function=from->info.symbol;
    sign("function @ %x",function);
    if (!function || function->info->type!=ST_FCT) result=ST_VOID;
    else {
      symnode *ret;
      ctxSpecifier *temp;
      sign("seeking local variables ...\n");
      ret=ctxSeekFrame(temp=ctxMakeSpec(SF_CLSS,SC_RETVAL),
		       function->info->extra.fctextra.symbols,1);
      ctxKillSpec(temp);
      result=ret?ret->info->type:ST_VOID;
    }
    break;
  }
  default:
    result=ST_VOID;
    break;
  }
  
  sign("type is %s\n",SymbolTypeNames[result]);
  leave();
  return result;
}
    
//----------------------------------------------------------------------
// descend dans les successeurs d'un noeud jusqu'à trouver un noeud
// littéral ou un nom. On extrait et on renvoie le type correspondant.
symtype getLvalueType(tt_node *from)
{
  symtype result=ST_VOID;
  enter(DBSUB|DBMISC,"getLvalueType");
  sign("seeking");
  tree2html("dbug/lvalue.html","getLvalueType parameter",from);
  for(;from && result==ST_VOID && from->type!=TT_NAME; from=from->heir) {
    sign("%s:",TokenName[from->token]);
    switch(from->token) {
    case GS_INT: result=ST_INT; sign("#INTEGER"); break;
    case GS_BOOL:result=ST_BOOL;sign("#BOOLEAN"); break;
    case GS_STR: result=ST_STR; sign("#STRING");  break;
    case GS_OBJSET:result=ST_SET;sign("#SET");break;
    default: 
      sign(".%i",from->type);
      break;
    }
  }
  sign("\n");
  if(from) {
    if(from->type==TT_NAME) {
      sign("trying to extract variable's type for %s\n",
	   from->info.symbol->name);
      result=from->info.symbol->info->type;
    }
  }
  sign("type is %s\n",SymbolTypeNames[result]);
  leave();
  return result;
}
#endif
