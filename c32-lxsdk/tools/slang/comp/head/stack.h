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

typedef struct stkElem{
  ushort token;
  tt_node *node;
  int lineno;
  char* fileno;
} stkElem;

// "bloc" du stack. Lorsqu'un bloc est plein, on crŠe un nouveau bloc
// et on le chaŒne au pr‚c‚dent.
// N.B. les ‚l‚ments sont COPIES dans le stack !!
typedef struct stkChunk{
  struct stkChunk *next;
  stkElem data[CHUNKSIZE];
} stkChunk;

// la pile elle-mˆme. top donne l'indice du PREMIER ‚l‚ment libre dans
// le Chunk de tˆte. si top==CHUNKSIZE, le bloc est plein.
typedef struct stkStack{
  stkChunk *chnk;            // premier chunk
  int top;                   // occupation de ce chunk
  int size;                  // nombre d'‚l‚ments pr‚sents.
  int ops;                   // nombre d'op‚rations effectu‚es.
  int refs;                  // nombre de r‚f‚rences non-locales.
} stkStack;


void stkPush(stkElem *elem);
void stkPop(stkElem *elem);
stkElem *stkRef(int idx);
void stkDump();
void stkReduce(int n);
stkElem *stkMakeElem(ushort token,tt_node *tree);
// placer dans TO le pointeur vers le sous-arbre de STACK[idx]
#define FROMSTACK(to,idx) to=stkRef(idx)->node; sign("fetch result : %x",to); if (!to){ ttCREATE_STANDARD(stkRef(idx)->token,NULL,to); }

// r‚cup‚rer la m‚moire occup‚e par un arbre: libŠre le i,Ax(B elt. de pile.
#define DISCARD(idx) if (stkRef(idx)->node) ttFreeNode(stkRef(idx)->node)

// retirer N positions du STACK, puis modifier l'‚l‚ment en tˆte 
// de stack.
#define REDUCE_STACK(n,t,nd) { stkElem temp; temp.token=t; temp.node=nd; temp.lineno=lineNo; temp.fileno=toCompile->filename;stkReduce(n+1); stkPush(&temp);}

extern stkStack stack;
#define CHECK_STACK(n,errmsg) if (stack.size>n) {compError(errmsg); error("Missing \"end\" suspected");}

extern int lineNo;
