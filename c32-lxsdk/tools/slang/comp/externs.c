/******
 **  G,Ai(Bn,Ai(Bration des commandes "extern" destin,Ai(Be ,A`(B permettre la liaison entre
 **  les fichiers g,Ai(Bn,Ai(Br,Ai(Bs par SlanG et les fichiers C "ordinaires".
 **----
 **  Last change: pype : 5.2.1 : generate #ifdefs for declarations ;)
 **                     11.2.1 : puts a {} at end of implements.
 **  Last debug : pype : 8.2.1 : 'leave' missing
 **                     15.2.1 : "missing" t[...]=0 in extractImplements()
 ******/

#include "global.h"
#include "externs.h"
#include <stdio.h>

char *types[]={
  "extern void *", "kdefInit", "kdefActivity", "kdsProcPtr", "kdsClient*"
};


extern FILE* output;

typedef struct koList{
  struct koList *next;
  xClass type;
  char *data;
} koList;

//! ajoute un ,Ai(Bl,Ai(Bment en t,Aj(Bte d'une liste, retourne la nouvelle liste.
static __inline__
koList *lCons(char *item, koList* l)
{
  koList *me=(koList *)palloc(sizeof(koList),1);
  me->next=l;
  me->data=item;
  return me;
}

//! d,Ai(Btruit compl,Ah(Btement une liste.
static __inline__
void lDiscard(koList *l)
{
  koList *t;
  for (;l;l=t) {
    t=l->next;
    cfree(l);
  }
}

koList *externs=NULL;
koList *implements=NULL;


void declare(char *name,xClass type)
{
  enter(DBSTORE,"declare");
  externs=lCons(name,externs);
  externs->type=type;
  leave();
}

void declareFile(char *filename) {
  char *fn=strdup(filename);
  char *name;
  char *target;
  int i;
  enter(DBMAIN,"declareFile");
  for (name=fn+strlen(fn)-1;
       name>fn && *name!='/' ;
       name--);
  name++;
  sign("basename = %s\n",name);
  sign("converting to ifdef name");
  target=(char*)palloc(1,strlen(name)+1);
  for (i=0;name[i];i++)
    target[i]=isalpha(name[i])?toupper(name[i]):'_';
  target[i-1]='H';
  sign(" %s",target);
  if (externs && externs->type==XFILE) 
    externs->data=target;
  else {
    externs=lCons(target,externs);
    externs->type=XFILE;
  }
  leave();
}



void generateDeclarations()
{
  koList *l,*k;
  int file=0;
  enter(DBSTORE,"generate declarations");
  fprintf(output,"#define __EXPORTS_C\n"
	  "#include <sys/global.h>\n"
	  "#include <sys/kds.h>\n"
	  "/* declarations */\n"
	  );
  
  for (l=NULL;externs;) {
    k=externs;
    externs=externs->next;
    k->next=l;
    l=k;
  }

  for (;l;l=l->next) {
    if (l->type!=XFILE) 
      fprintf(output,"%s %s;\n",types[l->type],l->data);
    else {
      // g,Ai(Bn,Ah(Bre un bloc  
      if (file) fprintf(output,"#endif\n");
      file++;
      fprintf(output,"#ifndef __%s\n",l->data);
    } 
  }
  if (file) fprintf(output,"#endif\n");
  fprintf(output,"\n/* datas */\n");
  leave();
}

extern int nbmethods;

tt_node *localImplements;

//---------------------------------------------------------------------------
//! ajoute une impl,Ai(Bmentation ,A`(B la liste des impl,Ai(Bmentations de ce serveur.
/*! name est le nom de l'interface utilis,Ai(Be. Nous, on va renvoyer comme nom
 *  le nom ,A`(B utiliser pour identifier de mani,Ah(Bre unique cette impl,Ai(Bmentation,
 *  c.,A`(B.d. ServerName_InterfaceName.
 * --> on suppose qu'il n'y a pas 2 serveurs qui ont le m,Aj(Bme nom, dans un 
 *     m,Aj(Bme module ;)
 *///------------------------------------------------------------------------
void addImplement(tt_node *name, tt_node* methods)
{
  tt_node *model=NULL;
  tt_node *number=NULL;
  char *tname;
  char *sname; //nom du serveur
  char *iname; // nom de l'interface

  int slen, ilen;

  enter(DBSUB,"addImplements");
 
  if (nbmethods>256) compError("too much methods");
  sign("making node \"%i\"\n",nbmethods);
  { 
    char *t=(char*)palloc(1,5);
    sign("target position is %x\n",t);
    sprintf(t,"%3i",nbmethods);
    number=ttMakeNode(GS_STRING_CST,TT_LITTERAL,t);
  }		  
  nbmethods=0;

  name->sibling=methods;
  methods->sibling=number;
  number->sibling=localImplements;

  ttCREATE_MODEL(localImplements?"{{name:%1},%3,{%2}},\n%4":
		 "{{name:%1},%3,{%2}}\n"
		 ,GC_VOID,name,model);
  localImplements=model;
  tree2html("dbug/localImplements.html",
	    "Liste des impl,Ai(Bmentations d'un serveur",localImplements);
  leave();
}


// vide la liste des impl,Ai(Bmentations courantes.
flushImplements()
{
  localImplements=NULL;
  //  ttCREATE_LIT(GC_VOID,"{}",localImplements);
}

// r,Ai(Bcup,Ah(Bre la liste des impl,Ai(Bmentations courantes, construit 
// un tableau les regroupant, lui donne le nom xxx_implements
// (ou xxx est le nom du serveur) et retourne (si on avait
// des impl,Ai(Bmentations) un noeud litt,Ai(Bral avec ce nom.
tt_node *extractImplements()
{
  tt_node *ret=NULL;
  tt_node *name=NULL;

  enter(DBSUB,"extractImplements");
  if (localImplements) {
    char *srvname; // nom du serveur
    char *svcname; // nom du service
    char *t;
    int srvlen,svclen;
    int i;

    /**
     * srvname                   svcname
     * +----------------+--+    +------------------+--+
     * | " S e r v e r "|00|    | " S e r v i c e "|00|
     * +---^-----------^+--+    +-----------------^+--+
     *    +1          +srvlen+1                 +svclen+1
     *
     *
     * t
     * +--------------+--+--------------------------+
     * | S e r v i c e|00|##########################|
     * +--------------+--+--------------------------+
     *
     * t                 +svclen+1
     * +--------------+--+-v-----------+--+---------+
     * | S e r v i c e _ | S e r v e r |00|#########|
     * +-^------------+^-+-------------+^-+---------+
     *   0         +svclen           +svclen+srvlen+1
     *
     * <------- svclen + srvlen +2 ------->
     */
    sign("retrieving names...\n");
    srvname=ctxName();
    svcname=(char *)ctxSpec(SF_MODL);

    sign("server = %s, service = %s",srvname,svcname);
    svclen=strlen(svcname)-2;
    srvlen=strlen(srvname)-2;
    t=(char *)palloc(1,svclen+srvlen+2);
    sign("memory callocated for path looks like : \n[%ac]\n",
	 svclen+srvlen+1,t);
    strncpy(t,svcname+1,svclen);
    t[svclen]='_';
    strncpy(t+svclen+1,srvname+1,srvlen);
    t[svclen+srvlen+1]=0;

    for (i=0;t[i];i++)
      if (!(isalpha(t[i])||isdigit(t[i]))) t[i]='_';

    sign(" path: %s\n",t);
    sign("creating name node\n");

    ttCREATE_LIT(GS_STRING_CST,t,name);
    name->sibling=localImplements;

    sign("creating model node\n");
    ttCREATE_MODEL("kdefImplement %1_implements[]={%2,{}};\n",GC_VOID,name,ret);
  } else {
    ttCREATE_STANDARD(GC_VOID,NULL,ret);
  }
  tree2html("dbug/lastFullImplements.html","",ret);
  implements=lCons((char *)ret,implements);
  leave();
  return name;
}

tt_node *Clients_definitions=NULL;

// construit progresssivement l'ensemble des clients d,Ai(Bfinis.
void addClient(tt_node *n)
{
  tt_node *root=NULL;
  enter(DBSUB,"addClient");

  n->sibling=Clients_definitions;
  ttCREATE_MODEL(Clients_definitions?"%2,\n%1":"%1\n",GC_VOID,n,root);
  Clients_definitions=root;
  tree2html("dbug/clients.html",
	    "liste des clients d'un module",Clients_definitions);
  leave();
}

void generateSubTrees()
{
  enter(DBSUB,"generateSubTrees");
  sign("adding clients definitions\n");
  if (Clients_definitions) {
    fprintf(output,"kdefClient define_clients[]={\n");
    ttWalkTree(Clients_definitions);
    fprintf(output,",{}};\n");
  } else {
    fprintf(output,"kdefClient define_clients[]={{}};\n");
  }
  sign("adding implementations definitions\n");
  for(;implements;implements=implements->next) 
    ttWalkTree((tt_node*)implements->data);
  leave();
}
