#include "global.h"
/************************************************************************
 ** Gestion du STACK sur lequel est plac‚ la traduction actuelle.      **
 **--------------------------------------------------------------------**
 ** Pour ‚viter de manquer de m‚moire lors la traduction, le STACK est **
 ** capable de s'agrandir dynamiquement: on utilise une double struc-  **
 ** -ture de pile:                                                     **
 ** o Une impl‚mentation par liste chaŒn‚e pour les "chunk" de la pile **
 ** o Une impl‚mentation par tableau/sommet … l'int‚rieur des "chunks" **
 **--------------------------------------------------------------------**
 ** Initial Release: PYPE - 4/3/2000                                   **
 ************************************************************************/ 
stkStack stack={NULL,CHUNKSIZE,0,0,0};
stkElem temporary_stack_elem;

// Placer un ‚l‚ment sur le stack. Si le Chunk courant est plein, 
// on en crŠe un nouveau que l'on lie au pr‚c‚dent.
void stkPush(stkElem *elem)
{
  enter(DBSTORE,"stack::Push");
  if (stack.top==CHUNKSIZE) {
    stkChunk *newtop;
    newtop=(stkChunk *)palloc(sizeof(stkChunk),1);
    if (!newtop) error("Lacks of Memory");
    newtop->next=stack.chnk;
    stack.chnk=newtop;
    stack.top=0;
  }
  memcpy(&(stack.chnk->data[stack.top]),elem,sizeof(stkElem));
  stack.top++;
  stack.size++;
  stack.ops++;
  leave();
}

// Extraire l'‚l‚ment en tˆte de Stack. Si le Chunk courant est vide, 
// on le libŠre et on travaille sur le pr‚c‚dent. Le paramŠtre pass‚
// est l'adresse du r‚cepteur pour l'‚l‚ment extrait.
void stkPop(stkElem *elem)
{
  enter(DBSTORE,"stack::Pop");
  if (stack.top==0) {
    stkChunk *freeme=stack.chnk;
    stack.chnk=freeme->next;
    cfree(freeme);
    stack.top=CHUNKSIZE;
  }
  if (!stack.chnk) error("Empty Stack");
  stack.top--;
  stack.size--;
  stack.ops++;
  memcpy(elem,&(stack.chnk->data[stack.top]),sizeof(stkElem));
  leave();
}

// recevoir un pointeur vers le i,Ax(B ‚l‚ment de la pile (la r‚f‚rence 0
// d‚signe l'objet en tˆte de pile, 1 l'‚l‚ment qui a ‚t‚ push‚ avant
// lui, etc.
stkElem *stkRef(int idx)
{
  int nbElems=stack.top;
  stkChunk *work;

  enter(DBSTORE|DBMISC,"stack::Ref");
  sign("looking for the right chunk");
  for(work=stack.chnk;work && idx>nbElems;work=work->next) {
    sign(".");
    idx-=nbElems;
    nbElems=CHUNKSIZE;
    stack.refs++;
  };
  sign("ok\n");
  if(!work) error("Reference out of limits!");
  sign("extracting item %i from chunk (total = %i)\n",idx,nbElems);
  leave();
  return &(work->data[(nbElems-1)-idx]);
}


// Il s'agit d'une version "trafiqu‚e" de Pop pour ‚viter les
// recopies inutiles de m‚moire lorsqu'il n'y a pas besoin de
// r‚cup‚rer les valeurs, mais uniquement de lib‚rer les positions
void stkReduce(int n)
{
  int i;
  
  enter(DBSTORE,"stack::Reduce");
  for (i=0;i<n;i++) {
    if (stack.top==0) {
      stkChunk *freeme=stack.chnk;
      stack.chnk=freeme->next;
      cfree(freeme);
      stack.top=CHUNKSIZE;
    }
    if (!stack.chnk) error("Empty Stack");
    stack.top--;
  }
  stack.size-=n;
  stack.ops++;
  leave();
}

#ifdef __DEBUG__
// Montrer le contenu de la pile.
void stkDump(void)
{
  int i;
  stkElem *top;
  sign("Showing Stack State: \n");
  sign("=====================\n");
  sign("%i elements available in stack\n",stack.size);
  sign("%i operations since last dump\n",stack.ops);
  sign("%i non-local references since last dump\n",stack.refs);
  sign("local chunk is %i%% used\n",(100*stack.top/CHUNKSIZE));
  //  anykey();
  for(i=0;i<stack.size;i++) {
    stkElem *t;
    sign("%i:",i);
    t=stkRef(i);
    if (ISCLASS(t->token)) sign("<%s>",TokenName[t->token]);
    else if (ISSYMBOL(t->token)) sign("'%s'",TokenName[t->token]);
    else sign("##UNKNOWN SYMBOL##");
    if (t->fileno) sign("\t\t(@%x--%s:%i",t->fileno,t->fileno,t->lineno);
    sign("\n");
  }
  top=stkRef(0);
  tree2html("dbug/stackdump.html","State of top-none",top->node);
  stack.refs=0;
  stack.ops=0;
}
#endif

extern int lineNo;

// construire un ‚l‚ment de pile. Si celui-ci doit ˆtre conserv‚, il 
// faudra le copier: un autre appel … stkMakeElem d‚truira cet objet.
stkElem *stkMakeElem(ushort token,tt_node *tree)
{
  temporary_stack_elem.token=token;
  temporary_stack_elem.node=tree;
  temporary_stack_elem.lineno=lineNo;
  temporary_stack_elem.fileno=toCompile->filename;
  return &temporary_stack_elem;
};
