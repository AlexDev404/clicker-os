#include <sys/global.h>
#include <koLib/setavl.h>
#include <koLib/cursor.h>

struct myNode {
  avlNode head;
  int key;
};

int intCompare(void* key1, void* key2)
{
  return (*(int*)key1) - (*(int*)key2);
}

int balanced(avlNode *h)
{
  int b1,b2;
  if (!h) return 0;
  //  sign("on node %x (key=%x)",h,h->data[0]);
  b1=balanced(h->son[0]);
  b2=balanced(h->son[1]);
  if (b1==b2) {
    if ((h->bal & AVL_BALSTATUS)!=AVL_BALANCED) {
      sign("h = %x , b1 = %i , b2 = %i , h->bal = %x\n",h,b1,b2,h->bal);
      error("WARNING: invalid balance for heights");
      anykey();
    }
    return b1+1;
  }
  if (b1==b2+1) {
    if ((h->bal & AVL_BALSTATUS)!=AVL_HEAVYLEFT) {
      sign("h = %x , b1 = %i , b2 = %i , h->bal = %x\n",h,b1,b2,h->bal);
      error("WARNING: invalid balance for heights");
      anykey();
    }
    return b1+1;
  }
  if (b1==b2-1) {
    if ((h->bal & AVL_BALSTATUS)!=AVL_HEAVYRIGHT) {
      sign("h = %x , b1 = %i , b2 = %i , h->bal = %x\n",h,b1,b2,h->bal);
      error("WARNING: invalid balance for heights");
      anykey();
    }
    return b2+1;
  }
  sign("h = %x , b1 = %i , b2 = %i , h->bal = %x\n",h,b1,b2,h->bal);
  error("WARNING: the tree is no more balanced!\n");
  anykey();
}


int seq[]={3,1,7,5,9,4};


main(int argc,char *argv[])
{
  avlTree mytree=setEmptySet(setAvlClass,sizeof(struct myNode),sizeof(int),
			     intCompare);
  struct myNode *t;
  int x;
  int max=(argc>1)?atoi(argv[1]):1024;
  int a;
  int add=0, del=0, notdel=0;
  dbInit();

  enter(DBMAIN,"main");

  for (x=0;x<16;x+=2) {
    t=(struct myNode *)calloc(1,sizeof(struct myNode));
    t->key=seq[x];
    avlAdd(&mytree,t,NULL);
    balanced(mytree.root);
  }

  

  anykey();
  srandom(time(NULL));
  


  while (1) {
    a=random()%0xffff;
    x=random()%0xfff;
    switch (a%10) {
    case 0 ... 4:
      t=(struct myNode *)calloc(1,sizeof(struct myNode));
      t->key=x;
      sign("adding %x @ %x\n",x,t);
      avlAdd(&mytree,t,NULL);
      //      balanced(mytree.root);
      add++;
      break;
    case 5 ... 8:
      sign("deleting %x\n",x);
      //      balanced(mytree.root);
      if (avlDel(&mytree,&x)) del++;
      else notdel++;
      //      balanced(mytree.root);
      break;
    case 9:
      sign("checking\n");
      balanced(mytree.root);
      printf("adds: %x, dels: %x, failed dels: %x\n",add,del,notdel);
      break;
    }
  }
  for(x=0;x<max;x+=2) {
    t=(struct myNode *)calloc(1,sizeof(struct myNode));
    t->key=x;
    sign("adding %x @ %x\n",x,t);
    avlAdd(&mytree,t,NULL);
    //    balanced(mytree.root);
  }
  for(x=1;x<max;x+=2) {
    t=(struct myNode *)calloc(1,sizeof(struct myNode));
    t->key=x;
    sign("adding %x @ %x\n",x,t);
    avlAdd(&mytree,t,NULL);
    //    balanced(mytree.root);
  }
  for (x=0;x<max;x+=2) {
    sign("deleting %x\n",x);
    avlDel(&mytree,&x);
    //    balanced(mytree.root);
  }
  leave();
}
