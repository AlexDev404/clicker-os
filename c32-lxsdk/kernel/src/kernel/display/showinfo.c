/*******************************************************************
 ** Name:      ShowInfo (nfo)                                     **
 **---------------------------------------------------------------**
 ** Goal:      Allows display of control informations and user    **
 **            interaction with a unique interface for all kernel **
 **            components.                                        **
 **---------------------------------------------------------------**
 ** Initial Release : Pype 30.09.00 - need a LostZone survey      **
 ** last change: pype - 20.10.00 - autoinit support.              **
 **              pype - 01.02.01 - launch actions only on MAKEcode**
 **              pype - 17.04.01 - sysLock on register & setaction**
 ** pype - 17.06.01 - added unregister and test                   **
 ******************************************************************/

#include <sys/global.h>
#include <sys/sos.h>
#include <sys/showinfo.h>
#include <sys/mutex.h>
#include <sys/tracking.h>


int _swapper(int no, void *data);
//! display system informations
struct nfoStatus nfoState = {0,0};
kMutex nfoLock;
int CurrentPannel=-1;
irqHandler nfoHandler={pname:"showinfo.c"};
extern byte eventType;


//===========================================================
//! Module initialisation, handlers set up
//===========================================================
/**** modinit_h ****/
kStatus nfoInit()
{
  enter(DBSUB,"info::init");

  sign("initializing console");
  nfoState.con=banners[3];
  nfoState.con.base=banners[3].limit;
  nfoState.con.nbrows=24;
  nfoState.con.limit+=banners[3].pitch*24;
  nfoState.con.color=LGREY;
  sign("setting handler");
  irqSetHandler(irq(1),&nfoHandler,
		_swapper,(void*)(&nfoState),
		IRQ_ACTIVE|IRQ_LEVELBLOCK,13);
  kprint("banner console : base=%x limit=%x pos=%i rows=%i pitch=%i\n",
	 banners[3].base,banners[3].limit,banners[3].currpos,
	 banners[3].nbrows,banners[3].pitch
	);

  kprint("info console : base=%x limit=%x pos=%i rows=%i pitch=%i\n",
	 nfoState.con.base,nfoState.con.limit,nfoState.con.currpos,
	 nfoState.con.nbrows,nfoState.con.pitch
	);

  kprintc(banners+3,"Info shower console -"
	"use CTRL+Fx to switch between infos pannels");
  leave();
  return SUCCESS;
}


//===========================================================
//! registers a new information provider (shower)
//===========================================================
int nfoRegister(char *name, void (*print)(console*))
{
  int nb=0;
  enter(DBMISC,"nfo::register");
  kSysLock(&nfoLock);
  if (nfoState.nb<NFO_MAX_SHOWERS) {
    nb=nfoState.nb++;
    sign("registering %s as shower #%i",name,nb);
    if (CurrentPannel==-1) 
      kprintc(&(nfoState.con),"%s bound to CTRL+F%i\n",name,nb+1);
    nfoState.list[nb].name=name;
    nfoState.list[nb].print=print;
  } else nb=-1;
  kSysUnlock(&nfoLock);
  return intleave(nb);
}

kStatus nfoUnregister(char *name,int no)
{
  enter(DBMISC,"nfo::unregister");
  kSysLock(&nfoLock);
  if (nfoState.nb>no && no>=0 && strcmp(nfoState.list[no].name,name)==0) {
    sign("unregistering shower #%i (%s)...\n",no,name);
    nfoState.list[no]=(nfoShower){NULL,NULL};
    sign("collecting free showers");
    if (no==CurrentPannel) {
       nfoState.nbActions=0;
       log(KLOG_LOG,0,"keys desactivated");
    }
    if (no==nfoState.nb-1)
      for (;nfoState.list[no].name==NULL;no--) {
	nfoState.nb--;
	sign(".");
      }
  } else log(KLOG_WARNING,0,"Invalid unregistration (%s,%i), nb=%i, s=%s",
         name,no,nfoState.nb,
         no>=nfoState.nb?"<out of bounds>":nfoState.list[no].name);
  kSysUnlock(&nfoLock);
  return intleave(SUCCESS);
}

kStatus nfoTest(int no)
{
  return (no==CurrentPannel);
}

//! define a key-to-action binding
void nfoSetAction(char k,void (*action)(console *con,char k))
{
  int i;
  enter(DBINT|DBSUB|DBMISC,"nfo::setAction");

  for(i=0;i<nfoState.nbActions;i++)
    if (nfoState.keyz[i].key==k) {
      sign("rebinding key %2x to %x\n",k,action);
      nfoState.keyz[i].action=action;
      leave();
      return;
    }
  if (nfoState.nbActions<NFO_MAX_ACTIONS) {
    int n;
    kSysLock(&nfoLock);
    n=nfoState.nbActions++;

    sign("binding action %1x:",n);
    nfoState.keyz[n].key=k;
    nfoState.keyz[n].action=action;
    sign("(%2x -> %x)\n",k,action);
    kSysUnlock(&nfoLock);
  } else sign("too much bindings :(\n");
  leave();
}

void _printAvlKeys(struct nfoStatus *d)
{
  char tested[]={sc(INSERT),sc(DELETE),
		 sc(HOME),sc(END),
		 sc(PGUP),sc(PGDN),
		 sc(ENTER),sc(PLUS),sc(MINUS)};
  char *pnames[]={
    "INS","DEL","H0M","END","Pup","Pdn","RET","KP+","KP-"
  };
  int i=0, fk=0;

  kprintc(banners+3,"%C%s .", 
	  CON_CLEAR,nfoState.list[CurrentPannel].name?:"<noname>");


  for (fk=0;fk<d->nbActions;fk++) {
    for (i=0;i<9;i++) {
      if (d->keyz[fk].key == tested[i]) {
	kprintc(banners+3,":%s:",pnames[i]);
      }
    }
  }
   
  kprintc(banners+3,".");


}

//===========================================================
//! multi-console handler.
/*! Will select one of the informations provider from a 
 *  CTRL+Fx key combo.
 *///========================================================
int _swapper(int no, void *data)
{
  struct nfoStatus *d=(struct nfoStatus*)data;
  int ctrl=dspTestKey(sc(CTRL));
  int fkeys;

  enter(DBINT|DBNFO,"nfo::swap");

  if (ctrl) {
  sign("CTRL is pressed...\n");
    for (fkeys=0;fkeys<NFO_MAX_SHOWERS;fkeys++)
      if (dspTestKey(sc(F1)+fkeys)) break;
    sign("F%i",fkeys);
    if (fkeys!=NFO_MAX_SHOWERS) {
      irqUnlock(1); // << so that we can still use keyboard if crashes.
      CurrentPannel=fkeys;
      log(KLOG_DEBUG,0,"swapping to shower %i (%s)",fkeys,
	  nfoState.list[fkeys].name?:"<noname>");
      d->nbActions=0;
      if (d->list[fkeys].print) {
	d->list[fkeys].print(&(d->con));
	_printAvlKeys(d);
      } else {
	sign("No shower registered on pannel %i",fkeys);
	kprintc(&(nfoState.con),"%C No shower registered on pannel %i",
		CON_CLEAR,fkeys);
      }
      SOS_show(4); // seems to be useless !?
      d->Active=1;
      return intleave(SUCCESS);
    }
  }
  if (!eventType && d->Active) {
    irqUnlock(1); // << so that we can still use keyboard if crashes.
    for (fkeys=0;fkeys<d->nbActions;fkeys++) {
      if (d->keyz[fkeys].action && dspTestKey(d->keyz[fkeys].key)) {
	kAction showinfo;
	struct cpuTrackState abort;
	kSetAction(&showinfo,"showinfo");
	if (!kaCatch(&showinfo,&abort)) {
	  sign("launching action %x for key %2x",
	       d->keyz[fkeys].action,d->keyz[fkeys].key);
	  d->keyz[fkeys].action(&(d->con),d->keyz[fkeys].key);
	  sign(" ok.\n");
	  kCompleteAction();
	} else kCancelAction();
      }
    }
  }
  return intleave(FAIL);
}




/**** modinit ****
      {"info shower",INIT_MISC,nfoInit,NULL},
*****************/

