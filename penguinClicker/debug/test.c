#define BOOLEAN
#include "global.h"


/* structures à tester */
enum cardinal{north,south,east,west};

typedef struct teststruc {
  int nombre;
  char *chaine;
  bool goon;
  int nombre2;
  char array[5];
  enum cardinal to;
}teststruct;



debugEnum debugCardinal[]={
  {north,"north"},
  {south,"south"},
  {east,"east"},
  {west,"west"},
  {-1,NULL}};

debugEnum debugClasses[]={
  {DBMAIN,"DBMAIN"},
  {DBSUB,"DBSUB"},
  {DBFILE,"DBFILE"},
  {DBMISC,"DBMISC"},
  {DBSTORE,"DBSTORE"},
  {0,NULL}
};

teststruct test={15,"Hello World",true,65536,{'h','e','l','l','o'},north};
#define offset(str,fld) ((void*)&str.fld-(void*)&str)

debugRecord testdebug={
  "teststruct", 6,
  {{"nombre",'i',offset(test,nombre)},
   {"chaine",'s',offset(test,chaine)},
   {"goon",'b',offset(test,goon),{"on","off"}},
   {"nombre2",'x',offset(test,nombre2)},
   {"array",'C',offset(test,array),{(void*)5,(void*)0}},
   {"to",'e',offset(test,to),{&debugCardinal}}
  }
};

int main(int argc,char *argv[]) 
{
  clpArg arg={argc,argv};
  clpProcess(clpOptions,arg);
  
  enter(DBMAIN,"main");
  sign("ready to perform test\n");
  anykey();
  sign("%r\n",&test,&testdebug);
  sign("%r\n",NULL,&testdebug);
  sign("%r\n",&test,NULL);
  sign("%e\n",north,&debugCardinal);
  sign("%e\n",east,&debugCardinal);
  sign("%e\n",12,&debugCardinal);
  sign("%e\n",north,NULL);
  sign("%B\n",DBMISC|DBFILE,&debugClasses);
  sign("%B\n",DBLEX|DBSUB,&debugClasses);
  sign("%B\n",255,NULL);
  leave();
}
