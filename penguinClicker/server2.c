#include <stdio.h>
#include <signal.h>
#include "clicker.h"

static struct oClockPrivate{
  int asleep;
  int rate;
  int count;
  int ticks;
} oc;

static kdsError ocGetTime(void *oC,int *m) {
  enter(DBMAIN,"ocGetTime");
  *m=oc.ticks;
  leave();
  return SUCCESS;
}

static kdsError ocReset(void *oC) {
  enter(DBMAIN,"ocReset");
  oc.count=oc.rate;
  oc.ticks=0;
  fprintf(stderr,"oClock:> Reset!\n");
  leave();
  return SUCCESS;
}

static kdsError ocSetTickRate(void *oC,int *m) {
  enter(DBMAIN,"ocSetTickRate");
  oc.rate=*(int*)m;
  fprintf(stderr,"oClock:> tickrate is now %i\n",oc.rate);
  leave();
  return SUCCESS;
}

static kdsError ocGetTickRate(void *oC,int *m) {
  enter(DBMAIN,"ocGetTickRate");
  fprintf(stderr,"oClock:> reading Tickrate\n");
  *m=oc.rate;
  leave();
  return SUCCESS;
}

static kdefImplement oClockDefs[]={
  {
    {name:"extended"},4,{
      {{name:"getTime"},(kdsProcPtr*)ocGetTime},
      {{name:"reset"},(kdsProcPtr*)ocReset},
      {{name:"setTickRate"},(kdsProcPtr*)ocSetTickRate},
      {{name:"getTickRate"},(kdsProcPtr*)ocGetTickRate}
    }
  },
  {}
};

static void oClockHandler(int i) {
  if(!(oc.count--)) {
    fprintf(stderr,"TaK\n");
    oc.ticks++;
    oc.count=oc.rate;
  } else  fprintf(stderr,"TiK\n");
  alarm(1);
}

static oClockOpen() {
  fprintf(stderr,"Starting o'Clock Server ...\n");
  oc.asleep=0;
  oc.rate=5;
  oc.count=5;
  oc.ticks=0;
  signal(SIGALRM,oClockHandler);
  alarm(1);
}

static oClockClose() {
  if (!oc.asleep) signal(SIGALRM,SIG_IGN);
  fprintf(stderr,"o'Clock Server Closed... \n");
  fprintf(stderr,"%i ticks occured",oc.ticks);
  anykey();
}

static oClockRespawn() {
  fprintf(stderr,"o'Clock Server Respawns...\n");
  oc.rate=5;
  oc.count=5;
  signal(SIGALRM,oClockHandler);
}

static oClockSleep() {
  if (!oc.asleep) {
    fprintf(stderr,"o'Clock Server disabled.\n");
    signal(SIGALRM,SIG_IGN);
    oc.asleep++;
  }
}

int oClockInit()
{
  kdsService *timesvc=
    (kdsService*)kdsLookup(NULL,"services.sys.time",NULL).ptr;
  kdsInterface *i2=
    kdsInterfaceCtor(0,kdsGetInterface(timesvc,"basic",KDSS_NONE));

  enter(DBMAIN,"oClockInit");

  kdsAddMethod(i2,"getTickRate");
  kdsAddInterface(timesvc,"extended",i2);

  kdsAddServer(timesvc,
	       kdsServerCtor("oClock",NULL,&oc,oClockOpen,oClockClose,
			     oClockRespawn,NULL,oClockSleep),
	       oClockDefs);
  leave();
};
