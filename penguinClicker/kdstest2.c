#include <stdio.h>
#include <signal.h>
#undef NULL
#include "clicker.h"

typedef struct entry {
  char *name;
  kdsBindingFlag flag;
  kdsValue value;
} entry;

#define STR(x) KDS_ATOMIC|KDSA_ALPHA, {str: x}
#define INT(x) KDS_ATOMIC|KDSA_INT, {i: x}
#define SET KDS_SET

entry symbols[]={
  {"system",SET},
  {"system.name",STR("Clicker32")},
  {"system.version",INT(0)},
  {"system.evolution",INT(3)},
  {"system.release",INT(3)},
  {""}
};

#include "kdsPolicy.c"

main(int argc,char *argv[])
{
 
  int i,dl,nbitems=0;
  
  dbInit();
  clickerInit();
  enter(DBMAIN,"main");

  kdsInit();
  for (i=0;*(symbols[i].name);i++) {
    sign("registering %s",symbols[i].name);
    kdsRegister(NULL,symbols[i].name,symbols[i].flag,symbols[i].value);
  }
  sign("all registrations performed\n");
  anykey();

  kdsUpdate(NULL,"system.name",(kdsValue){str:"Clicker32 microKernel"});
  
  kdsRegister(NULL,"system.welcome",KDS_ATOMIC|KDSA_ALPHA,
	      (kdsValue){str:"Enj0y our dimensi0n"});

  anykey();

  printf("Welcome to %s version %i.%i.%i\n",
	 kdsLookup(NULL,"system.name",NULL),
	 kdsLookup(NULL,"system.version",NULL), 
	 kdsLookup(NULL,"system.evolution",NULL),
	 kdsLookup(NULL,"system.release",NULL));
  printf("%s\n",kdsLookup(NULL,"system.welcome",NULL));
  kdsUnregister(NULL,"system.welcome");

  koListInit();
  kdsSvcInit();

  sign("ready to test the \"Services\" service\n");
  anykey();
  serverTest();
  sign("BigBen server Running...\n");
  for (i=0;i<10;i++) {
    sign("%i",i);
    anykey();
    messageTest();
  }
  registerTest();

  bugBenInit();
  testGoOn();
  oClockInit();
  testGoOn();
  messageTest2();
  removeTest();
  
  leave();
}

//#include "bigBen.c"
//#include "server2.c"

int messageTest() {
  int x;
  kdsService *svc;

  enter(DBMAIN,"messageTest");
  svc=(kdsService*)kdsLookup(NULL,"services.sys.time",NULL).ptr;
  sign("message @ %x\n",&x);
  
  x=2;
  if(kdsSend(svc,"basic:setTickRate",&x)==KDSE_OK) 
    sign("tickRate set to %i",x);
  else error("cannot send message");

  if (kdsSend(svc,"basic:getTime",&x)==KDSE_OK) {
    sign("according to services.sys.time.basic:getTime, it's %i o'click",
	 x);
  } else 
    error("cannot send message getTime on interface basic :(");
  leave();
}

int messageTest2() {
  int x;
  kdsService *svc;

  enter(DBMAIN,"messageTest");
  svc=(kdsService*)kdsLookup(NULL,"services.sys.time",NULL).ptr;
  sign("message @ %x\n",&x);
  
  x=2;
  if(kdsSend(svc,"basic:getTickRate",&x)==KDSE_OK) 
    error("invalid message sent successfully!");
  else sign("tickRate set to %i",x);
  leave();
}



#define getTime(x) kdsInvoque(c,0,&(x))
#define reset() kdsInvoque(c,1,NULL)
#define setRate(x) kdsInvoque(c,2,&(x))

kdsClient *c;
kdsProcPtr* mthd[3];
char* names[4]={"getTime","reset","setTickRate"};

int testGoOn() 
{
  int x,y;
  enter(DBMAIN,"testGoOn");
  sign("the test does go on...\n");
  y=1; setRate(y);
  anykey();
  for(x=0;x<3;x++) {
    getTime(y);
    while(y==0) {
      getTime(y);
      sign("it's %i o'click\n",y);
      anykey();
    }
    reset();
  }
  leave();
}


int registerTest() 
{

  kdsService *svc;
  int x,y;
  enter(DBMAIN,"registerTest");
  svc=(kdsService*)kdsLookup(NULL,"services.sys.time",NULL).ptr;
  y=0;
  if(c=kdsAddClient(svc,"basic",names,mthd)){
    sign("registering sucessful!\n");
    for (x=0;x<3;x++) {
      getTime(y);
      while(y==0) {
	getTime(y);
	sign("it's %i o'click\n",y);
       	anykey();
      }
      reset();
    }
  }
  else error("cannot register\n");
  leave();
}


int removeTest()
{
  kdsService *svc=(kdsService*)kdsLookup(NULL,"services.sys.time",NULL).ptr;
  
  enter(DBMAIN,"remove test");
  kdsRemoveServer(svc,"oClock");
  testGoOn();
  kdsRemoveServer(svc,"BugBen"); // attemp to remove an inexisting server ;)
  kdsRemoveServer(svc,"BigBen");
  testGoOn();                    // attemp to use a non-implemented interface
  leave();
}
