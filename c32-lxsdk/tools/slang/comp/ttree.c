#include "global.h"
#include "tank.h"
/*******************************************************************
 ** NODES & TRANSLATION TREES                                     **
 **---------------------------------------------------------------**
 ** D‚finitions & macros pour les arbres de traduction.           **
 **---------------------------------------------------------------**
 ** Last Change : Pype -- 18-06-00 : %% corrig‚ ds ttWalkTree     **
 ******************************************************************/

memObj *ttNodeAlloc=NULL;
FILE *output;
tt_node *the_void_node;

// Initialisation des objets m‚moire.
void ttInit(FILE *out)
{
  enter (DBSTORE,"Initializing Translation Tree");
  ttNodeAlloc=newMemObj(sizeof(tt_node),BOXSIZE);
  sign("Creating the void node");
  the_void_node=ttMakeNode(GC_VOID,TT_NONE);
  output=out;
  leave();
}


// construire un noeud d'arbre de traduction.
// token: ‚l‚ment de grammaire correspondant
// type:  MODEL,STANDARD,...
// les arguments suivants d‚pendent du type.
//---------------------------------------------------------
// ttMakeNode(x,TT_NONE);
// ttMakeNode(x,TT_LITTERAL,<valeur(texte)>);
// ttMakeNode(x,TT_NAME,<noeud d'informations pour ce symbole>);
// ttMakeNode(x,TT_STANDARD)
// ttMakeNode(x,TT_MODEL,<modŠle (ascii)>);
// ttMakeNode(x,TT_TANK);
tt_node *ttMakeNode(ushort token,tt_node_type type,...)
{
  tt_node *me;
  va_list infos;

  enter(DBSTORE,"ttNode::ttNode");
  va_start(infos,type);
  // allocation
  me=mallB(ttNodeAlloc);
  // initialisation standard
  me->sibling=NULL;
  me->heir=NULL;
  me->type=type;
  me->token=token;
  // initialisation sp‚cifique.
  switch(type) {
  case TT_NONE:
    sign("Warning, creating a typeless node!\n");
    break;
  case TT_LITTERAL:
    sign("Creating a LITTERAL node");
    me->info.lit_value=(char *) va_arg(infos,char *);
    sign(" (value = %s)\n",me->info.lit_value);
    break;
  case TT_NAME:
    sign("Creating a NAME node");
    me->info.symbol=(symnode *) va_arg(infos,symnode *);
    if (!me->info.symbol) sign("Warning: void symbol\n");
    else sign(" (symbolname = %s)\n",me->info.symbol->name);
    break;
  case TT_STANDARD:
    sign("Creating a STANDARD node");
    sign(" (class %s)\n",TokenName[me->token]);
    break;
  case TT_MODEL:
    sign("Creating a MODEL node");
    me->info.model=(char *)va_arg(infos,char *);
    if (!me->info.model) sign("Warning: void model\n");
    break;
  case TT_TANK:
    sign("Creating a TANK node");
    me->info.text=tnkWhere();
    break;
  }
  leave();
  return me;
}



// destructeur de noeuds.
// d‚truit r‚cursivement ses frŠres et enfants s'il en a.
void ttFreeNode(tt_node *me)
{
  enter(DBSTORE,"ttNode::~ttNode");
  
  if (me->sibling) ttFreeNode(me->sibling);
  if (me->heir) ttFreeNode(me->heir);
  freeB(ttNodeAlloc,me);
  leave();
}

// renvoyer le refø noeud fils. (0 pour le fils le + … gauche)
tt_node *ttHeirRef(tt_node *me, int ref)
{
  tt_node *ret;
  enter(DBSTORE,"ttNode::HeirRef");
  sign("accessing heir #%i of node %x\n",ref,me);
  ret=me->heir;
  sign("starting on node %x - ",ret);
  while (ret && ref) {
    sign("%x",ret);
    ret=ret->sibling;
    ref--;
  }
  if (ref) {
    sign("Warning: attempt to refer an absent node!\n");
    ret=the_void_node;
  }
  leave();
  return ret;
}


void ttNodeDump(tt_node *root,int depth)
{
  if (depth) {
    enter(DBSTORE|DBMISC,"ttNodeDump");
    switch(root->type) {
    case TT_TANK:
      sign("tank: ");
    case TT_NONE:
    case TT_STANDARD:
      sign("found standard node @ %x\n",root);
      // rien … construire -> renvoyer les fils dans l'ordre.
      sign("walking sons\n");
      if (root->heir) ttNodeDump(root->heir,depth-1);
      sign("walking siblings\n");
      if (root->sibling) ttNodeDump(root->sibling,depth);
    break;
  case TT_LITTERAL:
    // en principe, ce noeud est une feuille !
    sign("found a litteral node @ %x ",root);
    sign("it's value is %s\n",root->info.lit_value);
    sign("walking siblings\n");
    if (root->sibling) ttNodeDump(root->sibling,depth);
    break;
  case TT_NAME:
    // symbole->envoyer son nom. (une feuille aussi!)
    sign("found a name node @ %x ",root);
    sign("for symbol [%s]\n",root->info.symbol->name);
    sign("walking siblings\n");
    if (root->sibling) ttNodeDump(root->sibling,depth);
    break;
  case TT_MODEL: {
    char *c=root->info.model;
    sign ("found a model %s node @ %x",c,root);
    sign("walking sons\n");
    if (root->heir) ttNodeDump(root->heir,depth-1);
    sign("walking siblings\n");
    if (root->sibling) ttNodeDump(root->sibling,depth);
    break;
  }
    default:
    error("unexpected node type");
    break;
    }
    leave();
  }
}
// Parcourir complŠtement l'arbre et ‚crire le texte g‚n‚r‚ dans 
// le fichier de sortie.
void ttWalkTree(tt_node *root)
{
  enter(DBWALK,"ttWalkTree");
  sign("on node %x: ",root);
  switch(root->type) {
  case TT_NONE:
  case TT_STANDARD: {
    tt_node *sons;
    sign("found standard node @ %x\n",root);
    // rien … construire -> renvoyer les fils dans l'ordre.
    sign("walking sons\n");
    for(sons=root->heir;sons;sons=sons->sibling)
      ttWalkTree(sons);
    break;
  }
  case TT_LITTERAL:
    // en principe, ce noeud est une feuille !
    sign("found a litteral node @ %x ",root);
    sign("it's value is %s\n",root->info.lit_value);
    fprintf(output,"%s",root->info.lit_value);
    break;
  case TT_NAME:
    // symbole->envoyer son nom. (une feuille aussi!)
    sign("found a name node @ %x ",root);
    sign("for symbol [%s]\n",root->info.symbol->name);
    fprintf(output,"%s",root->info.symbol->name);
    break;
  case TT_TANK:
    // un texte complet-> demander d'afficher ce texte.
    sign("found a tank node @ %x\n",root);
    tnkRead(root->info.text,output);
    break;
  case TT_MODEL: {
    char *c=root->info.model;
    sign ("Realising model %s\n",c);
    while (*c) {
      sign(".");
      if (*c=='%') {
	c++;
	sign("escape code: %s",c);
	sign("%b the single %% character",(*c=='%'),"it's","it\'s not");
	if (*c=='%') {
	  fprintf(output,"%%"); // %% -> %
	  c++;
	}
	else {
	  int p=0;
	  sign("extracting number-");
	  if (*c=='0') {                 // %0xx% -> (xx-1)ø fils
	    while(isdigit(*c)){
	      p=p*10+(*c-'0');
	      c++;
	    }
	    p--;
	    sign("(value=%i)",p);
	    if (*c!='%') {
	      sign("troubles with model %s \n",c);
	      error("Model Error");
	    }
	    else c++;
	  }
	  else if (isdigit(*c)){         // %x -> (x-1)ø fils
	    sign("extracting digit");
	    p=(*c-'1');
	    c++;
	  }
	  else error("Model Error");
	  sign("looking for sub-node %i",p);
	  ttWalkTree(ttHeirRef(root,p));
	}
      }
      else {
	fprintf(output,"%c",*c);
	c++;
      }
    }
    break;
  }
  default:
    error("unexpected node type");
    break;
  }
  leave();
}

char *ttGetLitteral(tt_node *n) {
  for (;n && n->type!=TT_LITTERAL;n=n->heir);
  if (n) return n->info.lit_value;
  else return NULL;
}
