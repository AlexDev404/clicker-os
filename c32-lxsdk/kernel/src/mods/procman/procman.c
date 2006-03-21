/*************************************************************
 ** Process Informations Pannel                             **
 ** Should be distributed out of the kernel.                **
 **---------------------------------------------------------**
 ** This modules builds a control screen that will display  **
 ** infos about running processes, like the list of active  **
 ** threads, the amount of system it gets, etc.             **
 ** In a near future, you should also be able to trigger    **
 ** actions like freezing/restoring or killing a given      **
 ** process . . .                                           **
 **---------------------------------------------------------**
 ** To ensure good responsiveness from the system, a backend**
 ** thread is built at init and get the commands from the   **
 ** front-end (interrupt-driven) through a message queue.   **
 **---------------------------------------------------------**
 ** Last change:                                            **
 ** pype@17.5.4: no longer needed to xmap the threads tree  **
 *************************************************************/
@plugin "client.pl","symbols.pl","error.pl"

client "sys.process":pidTable as pid;
client "sys.scheduler":default as thread;
client "sys.showinfo":basic as nfo;
client "display":box as print;
client "sys.paging":frameViewer as pfv;
using  "showers":process as show;

#include <koLib/share.h>
#include <sys/resource.h>

#include <sys/kds.h>
#include <koLib/cursor.h>
#include <koLib/setavl.h>

#include "noexport.h"

group "ksyms.db" {
  dbp_type* import("dbPagingSetSpace") dbPagingSetSpace=NULL;
}

int nbitems;
int selitem;
void *selected_item;

int pannel;          //!< display pannel we got
int subpannel;
kdsService *tester;

int viewed;
int lastViewable;
struct pidnfo showed[20];

#define __USES_HYDE
//#define __MULTIPLE_ADDRESS_SPACE
#define __DEL_KILLS__

#ifdef __MULTIPLE_ADDRESS_SPACE

#define pgMapPtrs(x,y) (void*)pgMap(x,y)


void *xMapPage(pgSpace *space, dword linear)
{
  pgEntry *directory=NULL;
  pgEntry *pagetable=NULL;
  mmAddr_t tf=MM_NOTFOUND;
  void *page=NULL;

  enter(DBPAGING,"dbpager::xmap");

  sign("mapping directory %x...\n",space->pdbr_copy);
  directory=a2l(pfvMap(space->pdbr_copy/PG_SIZE));
  if (!directory) goto fail;

  sign("mapping table %i...\n",PG_DIRIDX(linear));
  tf=directory[PG_DIRIDX(linear)].ia.frame_addr;
  pagetable=a2l(pfvMap(tf));
  if (!pagetable) goto fail;

  sign("mapping page %i...\n",PG_TBLIDX(linear));
  page=(void*)pfvMap(pagetable[PG_TBLIDX(linear)].ia.frame_addr);

fail:
  if (pagetable) pfvUnmap(l2a(pagetable), tf);
  if (directory) pfvUnmap(l2a(directory), space->pdbr_copy/PG_SIZE);
  return xleave(page+(linear%PG_SIZE));
}


#define xUnmap(x) pfvUnmap(1,(dword)x)
#else
void *xMapPage(pgSpace *space,dword linear)
{
  return (void*) linear;
}
#define xUnmap(x)
#define spaceSearch(pdbr) (pgCurrSpace()->pdbr_copy==(pdbr))?pgCurrSpace():NULL
#endif


// we need a job ID for this.
unsigned ProcmanResourcesJID;
unsigned ProcmanThreadJID;
kStatus ResourcesPannelJob(struct kMsg *job);
kStatus ThreadInspectJob(struct kMsg *job);


kStatus init()
{
  enter(DBINIT,"process Shower::init");
  //  _init();
  if (!(pannel=nfoRegister("process",procmanDisplay)))
    return intleave(FAIL);
  if (!(tester=(kdsService*)kdsLookup(NULL,"services.showers",NULL).ptr))
    errlog(KLOG_ERROR,KERR_NOENT,"cannot retrieve showers service");

  ProcmanResourcesJID=hydeRegisterJob("procman-resources",ResourcesPannelJob);
  ProcmanThreadJID=hydeRegisterJob("procman-thread",ThreadInspectJob);

  if (!ProcmanResourcesJID || !ProcmanThreadJID)
    errlog(KLOG_ERROR,0,"unable to register hyde job for resources");
  return intleave(SUCCESS);
}

void reset()
{
  enter(DBINIT,"process Shower::reset");
  nfoUnregister("process",pannel);
  leave();
}

void getPids()
{
  kPid pid=0;
  kProcess *p;
  int i;
  
  lastViewable=0;
  enter(DBPROC|DBNFO,"procman::getpids");
  for (i=0; i<20; i++) {
    p=pidEnumerate(pid);
    if (p) {
      showed[i]=(struct pidnfo) { pid, p };
      pid=p->pid;
    } else {
      lastViewable=i;
      break;
    }
  }
  if (!lastViewable) {
    showed[0]=(struct pidnfo){
      pid:	sysProcess.pid,
      proc:    &sysProcess,
    };
    lastViewable=1;
  }
  leave();
}

/* just redraw the process table. Could be handled at interrupt level.
 */

void displayProcessTable(console *con)
{
  int i;
  enter(DBPROC|DBNFO,"procman::displayProcessTable");
  
  kprintc(con,"%CPID -- program name   --CPU--state",
	  CON_GOTO(2,3));
  for (i=0;i<lastViewable;i++) {
    if (i==viewed) kprintc(con,"%C",CON_COLOR(WHITE,BLUE));
    kprintc(con,"%C %4i  %s%C%2i%%    %c",
	    CON_GOTO(2,4+i),showed[i].pid,
	    showed[i].proc?showed[i].proc->progname:"invalid process",
	    0, // no cpu usage tracking available yet ...
	    showed[i].proc?showed[i].proc->stat:'?');
    if (i==viewed) kprintc(con,"%C",CON_COLOR(LGREY,BLACK));
  }
  leave();

}

char *procLevelStr[]={
  [KPROC_KERNAL]="kernel",
  [KPROC_SERVER]="server",
  [KPROC_USER] = " user ",
  [KPROC_BUGGY] ="BuGgY!",
};


void displayProcessInfos(console *con)
{
  kProcess *proc=showed[viewed].proc;
  int nbzombies;
  kThread *zlist;
  if (proc) {
    kprintc(con,"%CPID=%4i  kProcess @ %x",CON_GOTO(42,3),proc->pid,proc);
    kprintc(con,"%C                                     ",CON_GOTO(42,4));
    kprintc(con,"%Cstarted by : %s",CON_GOTO(42,4),proc->progname);
    kprintc(con,"%Clevel: %s  State: ",CON_GOTO(42,5),
		procLevelStr[proc->flags&KPROC_LEVEL]);
    switch(proc->stat) {
    case 'b': kprintc(con,"building"); break;
    case 'R': kprintc(con,"running "); break;
    case 's': kprintc(con,"sleeping"); break;
    case 'x': kprintc(con,"<killed>"); break;
    case 'z': kprintc(con,"<zombie>"); break;
    default:  kprintc(con,"undef(%2x)",proc->stat); break;
    }

    kprintc(con,"%Cspace @ %x (PDBR=%x)",CON_GOTO(42,7),proc->space,
	    proc->space->pdbr_copy);
    kprintc(con,"%CLDT=%4x  CODE%4x  DATA%4x",CON_GOTO(42,8),
		proc->ldt,proc->defCode,proc->defData);
    sign("counting zombies");
    for (nbzombies=0,zlist=proc->zombies;zlist;zlist=zlist->next,nbzombies++)
      sign(".");
    sign("done\n");
    kprintc(con,"%Cthreads: %4i active, %4i zombies",CON_GOTO(42,10),
		proc->nbthreads,nbzombies);
    kprintc(con,"%Cparent process = %4i",CON_GOTO(42,11),
		proc->parent?proc->parent->pid:0);
  }
  else {
    int i;
    for (i=3;i<12;i++)
    kprintc(con,"%C                                     ",CON_GOTO(42,i));

    kprintc(con,"%C-Nothing to show-",CON_GOTO(52,5));
  }

}

char threadStatus[]={
	'b',   // Building 
	'r',   // ready
	'x',   // executing
	's',   // sleeping
	'z',   // zombie
	'E',   // emergency (event processing)
	'?',
	'?',
};



void displayThreadsPannel(console *con)
{
  kProcess *proc=showed[viewed].proc;
  kThread *athread=NULL;
  int i;
//  int mapping=0;

  enter(DBNFO,"procman:displayThreadsPannel");

  kprintc(con,"%C  Threads  ",CON_GOTO(50,12));

  if (proc->stat!=KPROC_RUNNING) {
    kprintc(con,"%C  process is not running             ",CON_GOTO(42,14));
  }

  for (i=13;i<22;i++)
    kprintc(con,"%C                                     ",CON_GOTO(42,i));
  
  nbitems=proc->nbthreads;
  if (proc && proc->threads) {
    avl_object *thrds=NULL;
    avlcursor_object *lister=NULL;
    
    /*	if (proc->space!=pgCurrSpace()) {
      sign("mapping threads tree from %x to %x",
      proc->space,pgCurrSpace);
      
      thrds=xMapPage(proc->space,l2a(proc->threads));
      mapping=1;
      } else
    */
    thrds=proc->threads;
    
    kprintc(con,"%Cchecking threads [%x:%x]",CON_GOTO(2,23),
	    thrds,thrds->root);
    
    lister=(avlcursor_object*)avlMap(thrds);
    
    for (athread=(kThread*)lister->_class->move(lister,SET_SEEKBOF),i=0;
	 athread && i<10;
	 athread=(kThread*)lister->_class->move(lister,SET_SEEKNEXT),i++){
      kprintc(con,"%C#",CON_GOTO(20+i,23));
      
      if (i == selitem) {
	kprintc(con,"%C",CON_COLOR(YELLOW,BLACK));
	selected_item=athread;
      }
      kprintc(con,"%C [%4x] %s@%x, ss=%4x (%c%c%c)",CON_GOTO(42,13+i),
	      athread->TSS_ID,
	      athread->pname?athread->pname:"----",
	      athread->ptrTss->eip,athread->stack,
	      athread->waitItem?'w':threadStatus[athread->stat&KT_STATEMASK],
	      '-', // for events status
	      (athread->stat&KT_KILLING)?'k':'-'
	      );
      if (i == selitem) kprintc(con,"%C",CON_COLOR(LGREY,BLACK));

    }
    //	if (mapping) xUnmap(thrds);
    kprintc(con,"%C]",CON_GOTO(20+i,23));
    
    /** remove the lister to avoid interference with operations
     *  occuring in other address space ...
     */
    lister->_class->kill(lister);
  }
  leave();
}


kStatus displayResourcesPannel(console *con)
{
  enter(DBNFO|DBPROC,"procpannel::resources");
  kprintc(con,"%C Resources [-_-]",CON_GOTO(50,12));
  hydePostJob(ProcmanResourcesJID,con, showed[viewed].proc, NULL, HYDE_NOWAIT);
  return intleave(SUCCESS);
}



kStatus ResourcesPannelJob(struct kMsg *job)
{
  int i;
  kProcess *proc=job->data[1];
  console* con=job->data[0];
  
  enter(DBNFO|DBPROC,"procpannel::resources");
  kprintc(con,"%C Resources [O_O]",CON_GOTO(50,12));
  for (i=13;i<22;i++)
    kprintc(con,"%C                                     ",CON_GOTO(42,i));

  kaStep("switching to address space %i:%x",proc->pid,proc->space);
  pgSwitchSpace(proc->space);
  if (proc && proc->resources) {
    kresSegment *res=proc->resources;
    unsigned max;
    /*
      if (proc->space!=pgCurrSpace()) {
      kresSegment *resmap=NULL;
      sign("mapping resource segment from %x to %x",
      showed[viewed].proc->space,pgCurrSpace());
      
      resmap=xMapPage(showed[viewed].proc->space,l2a(res));
      if (!resmap) errlog(KLOG_WARNING,0,"can't map resource segment %x.%x",
      showed[viewed].proc->space,l2a(res));
      res=resmap;
      mapping=1;
      kprintc(con,"%C*",CON_GOTO(42,12));
      
      }
    */
    
    kprintc(con,"%C%i resources used on %i",CON_GOTO(42,13),res->avl,res->max);
    
    for (i=0,max=0;i<res->avl && max<10;i++) {
      switch(res->handle[i].state & KRES_USED) {
      case KRES_FREE:
	break;
      case KRES_USED:
	kprintc(con,"%C [%1i] %s @%x (%s)",CON_GOTO(42,14+max),
		i,res->handle[i]._class->id,res->handle[i].descr,
		(res->handle[i].state & KRES_CALLKILL)?"auto":"used");
	max++;
	break;
      }
    }
    
  //  if (mapping) xUnmap(res);
    kprintc(con,"%C Resources [^_^]",CON_GOTO(50,12));
    pgSwitchSpace(sysProcess.space);
  } else kprintc(con,"%C Resources ['_']",CON_GOTO(50,12));
  return intleave(SUCCESS);
}




void displaySpacePannel(console *con)
{
  pgSpace *ref=showed[viewed].proc->space;

  kprintc(con,"%C Addresses ",CON_GOTO(50,12));
  kprintc(con,"%C left=%x - right=%x",CON_GOTO(42,14),
	  ref->pointers.son[0],ref->pointers.son[1]);
  kprintc(con,"%C up=%x",CON_GOTO(42,15),ref->pointers.up);
}

struct ActionLogEntry {
  kError _errno;
  unsigned size;
  char msg[0];
};


kStatus ThreadInspectJob(struct kMsg *job)
{
  kProcess *proc=job->data[1];
  console *con=job->data[0];
  kThread *th=job->data[2];
  kAction *action=th->sg->action;
  unsigned na=0;

  static char *holdertype[]={"self","rply","free","glsn","grcv","drop"};

  enter(DBNFO|DBPROC,"procpannel::threadinspect");
  printBox(con,16,4,64,20,bigBox);
  kaStep("switching to address space %i:%x",proc->pid,proc->space);
  pgSwitchSpace(proc->space);

  kprintc(con,"%Cmbox-%s=%x<%x:%x:%x>",CON_GOTO(18,5),
	  holdertype[th->mbox.type],th->mbox.msg.code,
	  th->mbox.msg.data[0],th->mbox.msg.data[1],th->mbox.msg.data[2]);
  kprintc(con,"%Crport=%i, dport=%i",CON_GOTO(18,6),
	  th->replyPort, th->depositPort);
  kprintc(con,"%Cwait on %x, resume with %x (+%i)",CON_GOTO(18,7),
	  th->waitItem, th->resume, th->shield);
  while (action && na < 10) {
    kprintc(con,"%C%s %s#%i on %x (%2x)",CON_GOTO(18,8+(na++)),
	    action->_class?action->_class:"<init>", action->pname, 
	    action->serial, action->object,action->flags); 
    
    if (action->logger) {
      char *last[3]={};
      struct ActionLogEntry* ale=(struct ActionLogEntry*) sString(action->logger);

      while ((char*)ale < sHere(action->logger)) {
	if(ale->_errno) {
	  kprintc(con,"%C!%i>  %s",CON_GOTO(18,8+(na++)), ale->_errno, ale->msg);
	} else {
	  last[2]=last[1];
	  last[1]=last[0];
	  last[0]=ale->msg;
	}
	ale=(struct ActionLogEntry*)((char*)(ale+1)+ale->size);
      }
      if (last[2]) kprintc(con,"%C> %s",CON_GOTO(18,8+(na++)),last[2]);
      if (last[1]) kprintc(con,"%C> %s",CON_GOTO(18,8+(na++)),last[1]);
      if (last[0]) kprintc(con,"%C> %s",CON_GOTO(18,8+(na++)),last[0]);
    }

    action=action->prev;
  }
  pgSwitchSpace(sysProcess.space);
  return intleave(SUCCESS);
}



server "showers" {
  with thread myThread="kernal";
  with queue  myQueue ="default";

/* We define a KDS server to exchange infos between frontend (interrupt-driven)
 * and back-end (that might need heavy computations). This server will run in
 * a separated thread, so it won't hog the cpu in interrupt-disable mode.
 * Doing this way, we're also sure that our processings will be handled in
 * a specific address space :-)
 */
  implements process {
     //! this simply refreshes the screen. Nothing more...
    method refresh(void *s, console* con) {
      getPids();
      displayProcessTable(con);
      displayProcessInfos(con);
      
      if (showed[viewed].proc && 
	  (showed[viewed].proc->stat==KPROC_RUNNING ||
	   showed[viewed].proc->stat==KPROC_BUILDING)){
	switch(subpannel){
	case THREADS_PANNEL:
	  displayThreadsPannel(con);
	  break;
	case RESOURCES_PANNEL:
	  displayResourcesPannel(con);
	  break;
	case SPACE_PANNEL:
	  displaySpacePannel(con);
	  break;
	default:
	  break;
	}
      }
      return KDSE_OK;
    }

//! we need the 'killing' to occur this way to prevent locks on mrHyde.
    method dokill(void *s, console *con) {
      enter(DBNFO,"procman::dokill");
      sign("viewed=%i, proc=%x\n",viewed, showed[viewed].proc);
      if (dbPagingSetSpace) {
	sign("changing viewed address space\n");
	dbPagingSetSpace(showed[0].proc->space);
      }
      if (viewed) {
	sign("killing process #%i",viewed);
	log(KLOG_DEBUG,0,"request to kill process %i",showed[viewed].proc->pid);
	procKill(showed[viewed].proc,NULL);
      } else sign("cowardly refusing to kill process #%i",viewed);
      sign("sending cursor to proc#0\n");
      viewed=0;
      _show_refresh(NULL,con);
      kprintc(con, "%Cprocess kill request processed (%i)",
	      CON_GOTO(2,23),viewed);
      return intleave(KDSE_OK);
      
    }
  }
}



void sendRefresh(console *con, char ignored)
{
  kdsSend(tester,"process:refresh",con);
}

/* modifies the selected item in the right panel
*/
void previtem(console* con, char k)
{
  if (selitem>0) selitem--;
  else selitem=nbitems;
  sendRefresh(con,0);
}

void nextitem(console* con, char k)
{
  if (selitem<nbitems-1) selitem++;
  else selitem=0;
  sendRefresh(con,0);
}


void prevpid(console* con, char k)
{
  if (viewed>0) viewed--;
  sendRefresh(con,0);
}

void nextpid(console* con, char k)
{
  if (viewed<lastViewable-1) viewed++;
  sendRefresh(con,0);
}

void slidelf(console* con, char k)
{
  subpannel=(subpannel-1)%4;
  nbitems=0;
  selitem=0;
  sendRefresh(con,0);
}
void sliderg(console* con, char k)
{
  subpannel=(subpannel+1)%4;
  nbitems=0;
  selitem=0;
  sendRefresh(con,0);
}


void _killpid(console *con, char k)
{
  enter(DBNFO|DBPROC,"procman::[DEL]");
  kprintc(con, "%Cprocess kill request received (%i)",
	  CON_GOTO(2,23),viewed);
  kdsSend(tester,"process:dokill",con);
}

void viewAS(console *con,char k)
{
  if (dbPagingSetSpace) {
    dbPagingSetSpace(showed[viewed].proc->space);
  }
  if (subpannel==THREADS_PANNEL) {
    hydePostJob(ProcmanThreadJID,con,showed[viewed].proc,selected_item,HYDE_NOWAIT);
  }
  //kdsSend(tester,viewitem[subpannel],con);
}

void procmanDisplay(console *con)
{
   enter(DBNFO,"procman::display");
   kprintc(con,"%C",CON_CLEAR);
   printBox(con,0,2,80,21,bigBox);

   sendRefresh(con,0);
   printVline(con,40,2,20,209,207,179);
   printHline(con,40,12,40,195,182,196);


   nfoSetAction(sc(HOME),sendRefresh);
   nfoSetAction(sc(PGUP),previtem);
   nfoSetAction(sc(PGDN),nextitem);
   nfoSetAction(sc(MVUP),prevpid);
   nfoSetAction(sc(MVDN),nextpid);
   nfoSetAction(sc(MVLF),slidelf);
   nfoSetAction(sc(MVRG),sliderg);
   nfoSetAction(sc(DELETE),_killpid);
   nfoSetAction(sc(ENTER),viewAS);

   leave();

}

