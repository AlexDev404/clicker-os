/** BugBen is a buggy server for "time.basic" interface: it doesn't 
    implement the "reset" method.
    If such a server is loaded before any other, it will prevent 
    regulars servers to be loaded in the future (methods mismatch)
    and it will also prevents clients to get connected (no "reset").

    To avoid such situations, the system should define the "standard"
    interface before loading any server, even if it has no implementations
    for those interfaces.
**/

#include <stdio.h>
#include <signal.h>
#include "clicker.h"

extern kdsPolicy defPolicy;

static struct BigBenPrivate{
  int rate;
  int count;
  int ticks;
} bb;

static kdsError bbGetTime(void *b,int *m) {
  enter(DBMAIN,"bbGetTime");
  sign("message @ %x",m);
  *m=bb.ticks;
  leave();
  return SUCCESS;
}

static kdsError bbReset(void *s, kdsMessage *m) {
  bb.count=bb.rate;
  bb.ticks=0;
  fprintf(stderr,"BigBen:> Reset!\n");
  return SUCCESS;
}

static kdsError bbTickRate(void *s, kdsMessage *m) {
  bb.rate=*(int*)m;
  fprintf(stderr,"BigBen:> tickrate is now %i\n",bb.rate);
  return SUCCESS;
}


static kdefImplement bugBenDefs[]={
  {{name:"basic"},3,{{{name:"getTime"},(kdsProcPtr*)bbGetTime},
		     {{name:"ReSeT"},(kdsProcPtr*)bbReset},
		     {{name:"setTickRate"},(kdsProcPtr*)bbTickRate}}},
  {}
};

static void bigBenHandler(int i) {
  fprintf(stderr,"tic\n");
  if(!(bb.count--)) {
    fprintf(stderr,"tac\n");
    bb.ticks++;
    bb.count=bb.rate;
  }
  alarm(1);
}

static bigBenOpen() {
  sign("Starting BigBen Server ...\n");
  anykey();
  bb.rate=5;
  bb.count=5;
  bb.ticks=0;
  signal(SIGALRM,bigBenHandler);
  alarm(1);
}

static bigBenClose() {
  signal(SIGALRM,SIG_IGN);
  sign("BigBen Server Closed... \n");
  fprintf(stderr,"%i ticks occured",bb.ticks);
  anykey();
}

static bigBenRespawn() {
  sign("BigBen Server Respawns...\n");
  if (bb.rate<=0) bb.rate=5;
  bb.count=bb.rate;
  signal(SIGALRM,bigBenHandler);
}


//! simule l'ajout d'un serveur.
int bugBenInit()
{
  kdsService *timesvc=
    (kdsService*)kdsLookup(NULL,"services.sys.time",NULL).ptr;
  
  enter(DBMAIN,"bugBenInit");

  kdsAddServer(timesvc,
	       kdsServerCtor("BugBen",NULL,&bb,bigBenOpen,bigBenClose,
			     bigBenRespawn,NULL,NULL),
	       bugBenDefs);
  leave();
};
  
