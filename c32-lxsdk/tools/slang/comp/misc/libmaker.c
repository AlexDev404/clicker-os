/*******************************************************************
 ** LIBMAKER                                                      **
 **---------------------------------------------------------------**
 ** Construction des structures d'un objet sur base de son envi-  **
 ** -ronnement.                                                   **
 *******************************************************************/

#include "global.h"
#include "tank.h"
#ifdef __GUIDL__
/*==================================================================
  Tools
  ==================================================================*/

int libIsSection(ushort t)
{
  return (t==GC_OBJECT_DEF_BODY) || 
    (t==GC_REGS_SECTION) || (t==GC_AFTER_REGS) ||
    (t==GC_PROP_SECTION) || (t==GC_AFTER_PROP) ||
    (t==GC_HOLD_SECTION) || (t==GC_AFTER_HOLD) ||
    (t==GC_EVTO_SECTION) || (t==GC_AFTER_EVTO) ||
    (t==GC_FCT_SECTION) || (t==GC_EVTI_SECTION);
}

/*------------------------------------------------------------------
  libFindSection:
  Cherche une section dans le corps d'un objet. Renvoie NULL si 
  cette section n'est pas présente et la racine de la section sinon.
  ------------------------------------------------------------------*/
tt_node *libFindSection(ushort section,tt_node *root)
{
  tt_node *temp;
  
  enter(DBSUB,"lib:FindSection");
  for(temp=root;
      temp && libIsSection(temp->token) && temp->token!=GC_EVTI_SECTION;) {
    sign(".%s",TokenName[temp->token]);
    if(ttHeirRef(temp,0)->token==section) {
      sign("found on left\n");
      temp=ttHeirRef(temp,0);
      break;
    }
    else if(ttHeirRef(temp,0)->sibling && 
	    (ttHeirRef(temp,1)->token==section)) {
      sign("found on right\n");
      temp=ttHeirRef(temp,1);
      break;
    }
    temp=(ttHeirRef(temp,0)->sibling)?ttHeirRef(temp,1):ttHeirRef(temp,0);
  }
  tree2html("dbug/libFind.html",TokenName[section],temp);
  anykey();
  leave();
  if (!temp || temp->token!=section) return NULL;
  else return temp;
}

/*------------------------------------------------------------------
  libPasteAll:
  Paste le nom de tous les objets trouvés dans dans l'environnement
  correspondant à certains critères.
  Le critère est exprimé à travers le TYPE et la CLASSE par défaut.
  une valeur VOID pour un de ces deux paramètres signifie qu'il n'y
  a pas de contrainte particulière
  ------------------------------------------------------------------*/

void libPasteAll(symtype t,symclss c,avlTree *syms,void (*paster)(symnode *))
{
  ctxSpecifier *filter;
  symnode *node;

  enter(DBSUB|DBMISC,"lib:PasteAll");
  sign("preparing filter...");
  if (t && c) 
    filter=ctxMakeSpec(SF_CLSS|SF_TYPE,c,t);
  else if (c)
    filter=ctxMakeSpec(SF_CLSS,c);
  else if (t)
    filter=ctxMakeSpec(SF_TYPE,t);
  else 
    filter=TheNullSpecs;
  sign("applying");
  for(node=ctxSeekFrame(filter,syms,1);
      node; node=ctxSeekFrame(filter,syms,0)) {
    sign(".");
    paster(node);
  }
  sign("done\n");
  sign("killing filter\n");
  leave();
  ctxKillSpec(filter);
}

void libPasteType(symtype t)
{
  switch(t) {
  case ST_VOID: tnkPaste("void *"); break;
  case ST_INT:  tnkPaste("int ");   break;
  case ST_BOOL: tnkPaste("int ");   break;
  case ST_STR:  tnkPaste("char *"); break;
  case ST_SET:  tnkPaste("GtkWidget *"); break;
  default:      tnkPaste("void *"); break;
  }
}

/*===============================================================
  TRAITEMENT DES SECTIONS
  ===============================================================*/

/*---------------------------------------------------------------
  Rédiger la structure de l'objet gdl.
  ---------------------------------------------------------------*/

void libPasteOneRegister(symnode *node)
{
  tnkPaste("  ");
  libPasteType(node->info->type);
  tnkPaste(node->name);
  tnkPaste(";\n");
}

void libPasteOneComponent(symnode *node)
{
  tnkPaste("  gdl_");
  tnkPaste(node->info->extra.clss->name);
  tnkPaste("_object *"); 
  tnkPaste(node->name);
  tnkPaste(";\n");
}

void libPasteObject(char *name,avlTree *syms)
{
  enter(DBSUB,"lib:PasteObject");
  sign("* pasting prolog for %s\n",name);
  tnkPaste("typedef struct gdl_");
  tnkPaste(name);
  tnkPaste("_object {\n"
	   "  GtkWidget *gdl_gtk;\n"
	   "  gdl_object *gdl_holder;\n"
	   "  struct gdl_");
  tnkPaste(name);
  tnkPaste("_prop *prop;\n"
	   "  struct gdl_");
  tnkPaste(name);
  tnkPaste("_out *out;\n");

  sign("* pasting registers\n");
  libPasteAll(ST_VOID,SC_REG,syms,libPasteOneRegister);
  sign("* pasting components\n");
  libPasteAll(ST_OBJ,SC_COMPONENT,syms,libPasteOneComponent);

  sign("* epilog");
  tnkPaste("} gdl_");
  tnkPaste(name);
  tnkPaste("_object;\n\n");
  sign("* done");
  tnkPaste(DONE);
  leave();
}

/*--------------------------------------------------------------------
  Rédiger la structure de ses propriétés
  --------------------------------------------------------------------*/

void libPasteOneProperty(symnode *node)
{
  tnkPaste("  ");
  libPasteType(node->info->type);
  tnkPaste(node->name);
  tnkPaste(";\n");
}

char *objectName;
int propcount;
void libPastePropFlag(symnode *node)
{
  char buffer[16];

  tnkPaste(",\n     gdl_");
  tnkPaste(objectName);
  tnkPaste("_");
  tnkPaste(node->name);
  tnkPaste("_flag=");
  snprintf(buffer,16,"%i",propcount);
  tnkPaste(buffer);
  propcount=propcount<<1;
  if (propcount<=0) compError("too much properties");
}

void libPasteProps(char *name,avlTree *syms)
{
  enter(DBSUB,"lib:PasteProps");
  sign("* pasting enumeration\n");
  tnkPaste("enum { gdl_");tnkPaste(name);tnkPaste("_noflags=0");
  objectName=name;
  propcount=1;
  libPasteAll(ST_VOID,SC_PROP,syms,libPastePropFlag);
  tnkPaste("};\n");
  sign("* pasting prolog for %s\n",name);
  tnkPaste("typedef struct gdl_");
  tnkPaste(name);
  tnkPaste("_prop {\n");
  tnkPaste("  int gdl_present;\n");
  sign("* pasting properties\n");
  libPasteAll(ST_VOID,SC_PROP,syms,libPasteOneProperty);
  
  sign("* epilog");
  tnkPaste("} gdl_");
  tnkPaste(name);
  tnkPaste("_prop;\n\n");
  
  /* DECLARATION (pour les fenêtres, les objets récursifs, etc.) */
  tnkPaste("\n\ngdl_");tnkPaste(name);tnkPaste("_object *");
  tnkPaste("gdl_make_");tnkPaste(name);
  tnkPaste("(gdl_");tnkPaste(name);tnkPaste("_prop *prop);\n");
  
  sign("* done");
  tnkPaste(DONE);
  leave();
}

/*------------------------------------------------------------------
  Rédiger les évènements en sortie
  ------------------------------------------------------------------*/

void libPasteOneEvent(symnode *node)
{
  symlist *params;

  tnkPaste("  void (*");
  tnkPaste(node->name);
  tnkPaste(")(");
  
  for(params=node->info->extra.fctextra.params;params;params=params->next) {
    libPasteType(params->node->info->type);
    if(params->next) 
      tnkPaste(", ");
  }

  tnkPaste(");\n\n");
}

void libPasteOuts(char *name,avlTree *syms)
{
  enter (DBSUB,"lib:PasteOuts");

  sign("* pasting prolog for %s\n",name);
  tnkPaste("typedef struct gdl_");
  tnkPaste(name);
  tnkPaste("_out {\n");

  sign("* pasting events\n");
  libPasteAll(ST_VOID,SC_OUTEVT,syms,libPasteOneEvent);

  sign("* epilog");
  tnkPaste("} gdl_");
  tnkPaste(name);
  tnkPaste("_out;\n\n");

  sign("* done");
  tnkPaste(DONE);
  leave();
}


/*------------------------------------------------------------------
  Rédiger l'en-tête et la partie "statique" de la définition.
  ------------------------------------------------------------------*/
void libPasteProlog(char *name,avlTree *syms,int xtern)
{
  enter(DBSUB,"lib:PasteProlog");
  
  tnkPaste("\n\ngdl_");tnkPaste(name);tnkPaste("_object *");
  tnkPaste("gdl_make_");tnkPaste(name);
  tnkPaste("(gdl_");tnkPaste(name);tnkPaste("_prop *prop)");
  
  if (!xtern) {
    tnkPaste("\n{\n");
    tnkPaste("  packStruct *temp;\n");
    tnkPaste("  gdl_");tnkPaste(name);tnkPaste("_object *gdl_me;\n\n");
    tnkPaste("\n/* construction */\n");
    tnkPaste("  gdl_me=(gdl_");tnkPaste(name);tnkPaste("_object *)");
    tnkPaste("calloc(sizeof(gdl_");tnkPaste(name);tnkPaste("_object),1);\n");
    tnkPaste("  gdl_me->prop=prop;\n");
    tnkPaste("  gdl_me->out=(gdl_");tnkPaste(name);tnkPaste("_out *)");
    tnkPaste("calloc(sizeof(gdl_");tnkPaste(name);tnkPaste("_out),1);\n");
    tnkPaste("pckPush(&TheVoidPacker);\n");
  }
  else
    tnkPaste(";\n\n");

  tnkPaste(DONE);
  leave();
}

/*------------------------------------------------------------------
  Rédiger l'épilogue
  - pour un objet extern, il n'y en a pas!
  - pour les fenêtres, il faut afficher.
  - pour le reste, on doit juste renvoyer l'objet.
  ------------------------------------------------------------------*/

void libPasteEpilog(char *name,avlTree *syms,int xtern,int window)
{

  enter(DBSUB,"lib:PasteEpilog");
  if(!xtern){
    if(window) {
      int hasTitle;
      tnkPaste("{\n"
	       "GtkWidget *window;\n"
	       "window=gtk_window_new(GTK_WINDOW_TOPLEVEL);\n"
	       "add(window,temp->root);\n"
	       "gdl_me->gdl_gtk=window;\n");
      ctxPush("lib:looking for title",TheNullSpecs,syms);
      hasTitle=(int)ctxFind("title");
      ctxPop();
      tnkPaste("gtk_window_set_title(GTK_WINDOW(window)");
      if (hasTitle) 
	tnkPaste(",gdl_me->prop->title);\n");
      else
	tnkPaste(",\"GuIDL Y2K\");\n");
      tnkPaste("gtk_widget_show_all(window);\n");
      tnkPaste("}\n");
    }
    else 
      tnkPaste("gdl_me->gdl_gtk=temp->root;\n");
  }
  tnkPaste(DONE);
  leave();
}

/*==================================================================
  Construit les structures accompagnant la fonction MAKE de l'objet
  ------------------------------------------------------------------
  - gdl_<obj>_object : déclaration des composants privés
  - gdl_<obj>_prop:    déclaration des propriétés
  - gdl_<obj>_out:     déclaration des évènements en sortie.
  ------------------------------------------------------------------
  le texte généré est placé sur le TANK et on renvoie un noeud STD
  regroupant les différentes traductions.
  On suppose que libMakeStructs reçoit le noeud correspondant à 
  <object-def-body>.
  Le contexte doit porter le nom de l'objet et son arbre de symbole
  au sommet est celui des symboles de l'objet.
  ==================================================================*/

tt_node *libMakeStructs(tt_node *body,int xtern,int window)
{
  //---------------------------------------------------------
  // Informations générales sur les structures à construire.
  avlTree *syms=ctxTop()->syms;
  char *name=ctxName();
  //---------------------------------------------------------
  // noeuds utilisés pour la construction de la traduction

  tt_node *evto=NULL;     // gdl_<obj>_out
  tt_node *evti=NULL;     // gdl_<obj>_<xxx>_event
  tt_node *object=NULL;   // gdl_<obj>_object
  tt_node *fctn=NULL;     // gdl_<obj>_<xxx>_mthd
  tt_node *hold=NULL;     // gdl_<obj>_make
  tt_node *prop=NULL;     // gdl_<obj>_prop

  tt_node *prolog=NULL;   // gdl_<obj>_make {
  tt_node *regi=NULL;
  tt_node *prpi=NULL;     // gdl_<obj>_prop
  tt_node *epilog=NULL;   // gdl_<obj>_make }
  tt_node *clse=NULL;

  tt_node *collector=NULL;

  enter(DBSUB,"lib:MakeStructs");
  sign("making %s\n",name);

  tree2html("dbug/libMake.html",name,body);
  
  sign("retrieving subsection from translation tree");
  prpi=libFindSection(GC_PROP_SECTION,body);
  tree2html("dbug/libprop.html","out section",prpi);
  sign(".p");
  regi=libFindSection(GC_REGS_SECTION,body);
  tree2html("dbug/libregs.html","out section",regi);
  sign(".r");
  evto=libFindSection(GC_EVTO_SECTION,body);
  tree2html("dbug/libevto.html","out section",evto);
  sign(".o");
  fctn=libFindSection(GC_FCT_SECTION,body);
  tree2html("dbug/libfct.html","fct section",fctn);
  sign(".f");
  hold=libFindSection(GC_HOLD_SECTION,body);
  tree2html("dbug/libhold.html","hold section",hold);
  sign(".h");
  evti=libFindSection(GC_EVTI_SECTION,body);
  tree2html("dbug/libevti.html","in section",evti);
  sign(".i");
  sign("done\n");

  sign("building missing structures...");
  object=ttMakeNode(GC_VOID,TT_TANK);
  libPasteObject(name,syms);
  sign(".o");
  prop=ttMakeNode(GC_VOID,TT_TANK);
  libPasteProps(name,syms);
  sign(".p");
  prolog=ttMakeNode(GC_VOID,TT_TANK);
  libPasteProlog(name,syms,xtern);
  sign(".{");
  epilog=ttMakeNode(GC_VOID,TT_TANK);
  libPasteEpilog(name,syms,xtern,window);
  sign(".}");
  if (!evto) {
    evto=ttMakeNode(GC_VOID,TT_TANK); 
    libPasteOuts(name,syms);
  }
  if (!evti) evti=ttMakeNode(GC_VOID,TT_STANDARD);
  if (!regi) regi=ttMakeNode(GC_VOID,TT_STANDARD);
  if (!prpi) prpi=ttMakeNode(GC_VOID,TT_STANDARD);
  if (!hold){
    if (!xtern) compWarning("this should have a 'hold' section!");
    hold=ttMakeNode(GC_VOID,TT_MODEL,"temp=pckPop();\n");
  }
  if (!evti) evti=ttMakeNode(GC_VOID,TT_STANDARD);
  if (!fctn) fctn=ttMakeNode(GC_VOID,TT_STANDARD);
  sign(".e");
  sign("done\n");

  clse=ttMakeNode(GC_VOID,TT_TANK);
  tnkPaste("return gdl_me;\n");
  tnkPaste("}\n");
  tnkPaste(DONE);

  sign("linking");
  object->sibling=prop;  sign(".o");
  prop->sibling=evto;    sign(".p");
  evto->sibling=fctn;    sign(".e");
  fctn->sibling=prolog;  sign(".f");
  prolog->sibling=regi;  sign(".{");
  regi->sibling=prpi;    sign(".P");
  prpi->sibling=hold;    sign(".R");
  hold->sibling=epilog;  sign(".h");
  epilog->sibling=evti;  sign(".M");
  evti->sibling=clse;    sign(".i");
  clse->sibling=NULL;    sign(".}");
  

  tree2html("dbug/libMakerOut.html",name,object); anykey();
  sign("collecting");
  collector=ttMakeNode(GC_VOID,TT_STANDARD);
  collector->heir=object;
  sign("done\n");
  tree2html("dbug/libMakerOut.html",name,collector);
  leave();
  return collector;
}
#endif
