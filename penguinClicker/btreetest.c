#include <sys/global.h>
#include <koLib/setBtree.h>

char *minkey="";

int StrCompare(void* key1, void* key2)
{
  char *c1,*c2;
  if (!*(char**)key1) key1=&minkey;
  if (!*(char**)key2) key2=&minkey;
  for (c1=*(char**) key1,c2=*(char**)key2;*c1 && *c1==*c2;c1++,c2++);
  return (*c1)-(*c2);
}

char* name[]={
  "Piet","Pierrick","Pype","Tbob", "Nowan","Tog","Pascal K.", "Kris",
  "Gino","Hugh","Raff","TnTY","Udev/WiS", "Udev/Pinky",  "Paradise/Valdor","Paradise/Gedeon","Badman",
  "Bilou","Bouli", "RubishBinn","Cpt Blood", "Calimero","TwinBee","FlowerPower", "Big Caterpillar",
  "Rabbit","Froggy",
  "Pascal A.","Pascal B.","Pascal C.",
  "Pascal D.","Pascal E.","Pascal F.",
  "Pascal G.","Pascal H.","Pascal I.","Sir Owl","Mushroom Elder","Toaddy","Mr. Tree","AppleMan","BubbleBat","BubbleFish",
  "Mario","Luigi","Yoshi","Zorro", "MechaKoopa","Koopa","Bowser","Princess",
  "Donkey","Diddy","Cranky","Grany","Funky","Candy","Swanky","Krool",
  "Z00",  "Z01",  "Z02",  "Z03",  "Z04",  "Z05",  "Z06",  "Z07",  "Z08",
  "Z10",  "Z11",  "Z12",  "Z13",  "Z14",  "Z15",  "Z16",  "Z17",  "Z18",
  "Y00",  "Y01",  "Y02",  "Y03",  "Y04",  "Y05",  "Y06",  "Y07",  "Y08",
  "Y10",  "Y11",  "Y12",  "Y13",  "Y14",  "Y15",  "Y16",  "Y17",  "Y18",
  "U00",  "U01",  "U02",  "U03",  "U04",  "U05",  "U06",  "U07",  "U08",
  "U10",  "U11",  "U12",  "U13",  "U14",  "U15",  "U16",  "U17",  "U18",
  "V00",  "V01",  "V02",  "V03",  "V04",  "V05",  "V06",  "V07",  "V08",
  "V10",  "V11",  "V12",  "V13",  "V14",  "V15",  "V16",  "V17",  "V18",
  "Z°°",  "Z°!",  "Z°2",  "Z°3",  "Z°4",  "Z°5",  "Z°6",  "Z°7",  "Z°8",
  "Z!°",  "Z!!",  "Z!2",  "Z!3",  "Z!4",  "Z!5",  "Z!6",  "Z!7",  "Z!8",
  "Y°°",  "Y°!",  "Y°2",  "Y°3",  "Y°4",  "Y°5",  "Y°6",  "Y°7",  "Y°8",
  "Y!°",  "Y!!",  "Y!2",  "Y!3",  "Y!4",  "Y!5",  "Y!6",  "Y!7",  "Y!8",
  "U°°",  "U°!",  "U°2",  "U°3",  "U°4",  "U°5",  "U°6",  "U°7",  "U°8",
  "U!°",  "U!!",  "U!2",  "U!3",  "U!4",  "U!5",  "U!6",  "U!7",  "U!8",
  "V°°",  "V°!",  "V°2",  "V°3",  "V°4",  "V°5",  "V°6",  "V°7",  "V°8",
  "V!°",  "V!!",  "V!2",  "V!3",  "V!4",  "V!5",  "V!6",  "V!7",  "V!8",

  ""
};

int search[]={1,2,3,5,7,11,13,17,19,23,29,31,255};

typedef struct node{
  char *key;
  int value;
} dnode;

typedef struct indexnode{
  char *key;
  setBtNode *ptr;
} inode;


bTree *t;

void treeview(setBtNode *n,int level, char* txt)    {
  int i;
  if (level > t->levels) error("loop in the tree !");
  for (i=0;i<level;i++) sign("  ");
  sign("[%s]=",txt);
  if (n && (n->flags & BT_LEAF)) {
    sign("leaf node @ %x, %i items:",n,n->items);
    for (i=0;i<n->items;i++)
      sign("(%s)",((dnode*)n->data)[i].key);
    sign("\n");
  } else if (n) {
    sign("index node @ %x, %i items:\n",n,n->items);
    for (i=0;i<n->items;i++)
      treeview(((inode*)n->data)[i].ptr,level+1,
	       ((inode*)n->data)[i].key);
  }
  else sign("invalid node\n");
}



main(int argc,char *argv[])
{
 
  struct node n;
  int i,dl,nbitems=0;
  
  dbInit();
  enter(DBMAIN,"main");

  t=(bTree*)btCtor(sizeof(struct node),sizeof(char*),StrCompare);

  sign("Add Test");
  for (i=0;*name[i];i++) {
    sign("now inserting %s:\n",name[i]);
    anykey();
    n.key=name[i];
    n.value=i;
    btAdd(t,&n);
    treeview(t->root,0,"TREE");
    nbitems++;
  }
  enter(DBMAIN,"treeview");
  treeview(t->root,0,"TREE");
  leave();
  sign("there are %i items in that tree\n",nbitems);
  anykey();

  sign("find test\n");
  dl=DbLvl; DbLvl=2;
  for (i=0;*name[i];i++) {
    n.key=name[i];
    sign("now looking for %s",name[i]);
    if (!btFind(t,&n,&n)) error("record not found !?");
    if (n.value!=i) error("invalid record !?");
    sign(".");
  }
  sign("done\n");
  anykey();
  DbLvl=dl;

  sign("listing...\n");
  {
    xsetcursor_object *bc=t->_class->map((xset_object*)t);
    dnode *record;
    
    for (record=bc->_class->move(bc,SET_SEEKBOF);
	 record; record=bc->_class->move(bc,SET_SEEKNEXT)) {
      sign("record @%x:(%x %x)\n",record, record->key,record->value);
      sign("%s - %i\n", record->key, record->value);
      anykey();
      if (!(record->value % 8)) {
	t->_class->del((xset_object*)t,record);
	treeview(t->root,0,"TREE");
      }
    }
    bc->_class->dtor(bc);
  }



  sign("delete test\n");
  for(i=4;i<32;i+=8) {
    enter(DBMAIN,"treeview");
    treeview(t->root,0,"TREE");
    leave();
    n.key=name[i];
    sign("deleting %s\n",name[i]);
    anykey();
    if (!btDel(t,&n)) error("cannot delete !?");
  }
  


  sign("listing...\n");
  {
    xsetcursor_object *bc=t->_class->map((xset_object*)t);
    dnode *record;
    int toinsert=0;
    
    for (record=bc->_class->move(bc,SET_SEEKBOF);
	 record; record=bc->_class->move(bc,SET_SEEKNEXT)) {
      sign("record @%x:(%x %x)\n",record, record->key,record->value);
      sign("%s - %i\n", record->key, record->value);
      anykey();
      if ((record->value > toinsert) && (toinsert < nbitems)) {
	n.key=name[toinsert];
	n.value=255;
	sign("adding back %s",name[toinsert]);
	t->_class->add((xset_object*)t,&n);
	treeview(t->root,0,"TREE");
	toinsert+=4;
      }
    }
    bc->_class->dtor(bc);
  }

  for(i=1;i<32;i+=2) {
    enter(DBMAIN,"treeview");
    treeview(t->root,0,"TREE");
    leave();
    n.key=name[i];
    sign("deleting %s\n",name[i]);
    anykey();
    if (!btDel(t,&n)) error("cannot delete !?");
  }
  enter(DBMAIN,"treeview");
  treeview(t->root,0,"TREE");
  leave();
  anykey();
  leave();
}
