/* -- slang -- */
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


#include <api/kernel.api>
#include <sys/global.h>

#define __SYS__PROCESS_PIDTABLE_PREFIX(x) pid##x
#include <api/process.api>
#include <koLib/share.h>

#define __SYS__SCHEDULER_DEFAULT_PREFIX(x) thread##x
#include <api/kthread.api>

#include <sys/resource.h>

#define __SYS__SHOWINFO_BASIC_PREFIX(x) nfo##x
#define __DISPLAY_BOX_PREFIX(x) print##x
#include <api/display.api>

#define __SYS__PAGING_FRAMEVIEWER_PREFIX(x) pfv##x
#include <api/kpaging.api>
#include <sys/kds.h>
#include <koLib/cursor.h>
#include <koLib/setavl.h>
#include <slang.h>

#include "noexport.h"

symbols
import("ksyms.dbPagingSetSpace") dbp_type *dbPagingSetSpace=NULL;

end



int pannel;          //!< display pannel we got
int subpannel;
kdsService *tester;

int viewed;
int lastViewable;
struct pidnfo showed[20];

#define __MULTIPLE_ADDRESS_SPACE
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
  page=pfvMap(pagetable[PG_TBLIDX(linear)].ia.frame_addr);

fail:
  if (pagetable) pfvUnmap(l2a(pagetable), tf);
  if (directory) pfvUnmap(l2a(directory), space->pdbr_copy/PG_SIZE);
  return xleave(void*,page+(linear%PG_SIZE));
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

kStatus init()
{
  enter(DBINIT,"process Shower::init");
  //  _init();
  if (!(pannel=nfoRegister("process",procmanDisplay)))
    return intleave(FAIL);
  if (!(tester=(kdsService*)kdsLookup(NULL,"services.showers",NULL).ptr))
    errlog(KLOG_ERROR,KERR_NOENT,"cannot retrieve showers service");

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
	'b',
	'r',
	'R',
	's',
	'z',
	'?',
	'?',
	'?',
};



void displayThreadsPannel(console *con)
{
  kProcess *proc=showed[viewed].proc;
  kThread *athread=NULL;
  int max,i;
  int mapping=0;

  enter(DBNFO,"procman:displayThreadsPannel");

  kprintc(con,"%C  Threads  ",CON_GOTO(50,12));

  if (proc->stat!=KPROC_RUNNING) {
    kprintc(con,"%C  process is not running             ",CON_GOTO(42,14));
  }

  for (i=13;i<22;i++)
    kprintc(con,"%C                                     ",CON_GOTO(42,i));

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

	for (athread=(kThread*)lister->_class->move(lister,SET_SEEKBOF),max=0;
	     athread && max<10;
	     athread=(kThread*)lister->_class->move(lister,SET_SEEKNEXT),max++){
	  kprintc(con,"%C#",CON_GOTO(20+max,23));
	     kprintc(con,"%C [%4x] eip=%x, ss=%4x (%c%c%c)",CON_GOTO(42,13+max),
		athread->TSS_ID,athread->ptrTss->eip,athread->stack,
		threadStatus[athread->stat&KT_STATEMASK],
		(athread->stat&KT_PROCESSINGEVENT)?'E':(
		  (athread->stat&KT_PENDINGEVENT)?'e':'-'
		),
		(athread->stat&KT_KILLING)?'k':'-'
	     );
	}
	if (mapping) xUnmap(thrds);
	kprintc(con,"%C]",CON_GOTO(20+max,23));

	/** remove the lister to avoid interference with operations
	 *  occuring in other address space ...
	 */
	lister->_class->kill(lister);
  }
  leave();
}

kStatus displayResourcesPannel(console *con)
{
  kresSegment *res=NULL;
  int mapping=0;
  int i;

  enter(DBNFO|DBPROC,"procpannel::resources");
  kprintc(con,"%C Resources ",CON_GOTO(50,12));
  for (i=13;i<22;i++)
    kprintc(con,"%C                                     ",CON_GOTO(42,i));

  if (showed[viewed].proc && showed[viewed].proc->resources) {
     int max;
#ifdef __PORTED__
     res=showed[viewed].proc->resources;
     if (showed[viewed].proc->space!=pgCurrSpace()) {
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

     if (mapping) xUnmap(res);
#endif

  }
  return intleave(SUCCESS);
}

void displaySpacePannel(console *con)
{
  pgSpace /**spc,*/*ref=showed[viewed].proc->space;

  kprintc(con,"%C Addresses ",CON_GOTO(50,12));
  /*  spc=spaceSearch(ref->pdbr_copy);
  if (spc!=ref)
    kprintc(con,"%C mismatch %x!=%x",CON_GOTO(42,14),ref,spc);
  else {
  */
    kprintc(con,"%C left=%x - right=%x",CON_GOTO(42,14),
	ref->pointers.son[0],ref->pointers.son[1]);
    kprintc(con,"%C up=%x",CON_GOTO(42,15),ref->pointers.up);
    //  }
}




server("process","showers")
_thread_("kernal") myThread;
_queue_("default") myQueue;

/* We define a KDS server to exchange infos between frontend (interrupt-driven)
 * and back-end (that might need heavy computations). This server will run in
 * a separated thread, so it won't hog the cpu in interrupt-disable mode.
 * Doing this way, we're also sure that our processings will be handled in
 * a specific address space :-)
 */
implements("process")
     //! this simply refreshes the screen. Nothing more...
method("refresh") _refresh(void *s,console *con)
{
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
  }
  }
  return KDSE_OK;
}

//! we need the 'killing' to occur this way to prevent locks on mrHyde.
method("dokill") _dokill(void *s, console *con) 
{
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
  _refresh(NULL,con);
  kprintc(con, "%Cprocess kill request processed (%i)",
	  CON_GOTO(2,23),viewed);
  return intleave(KDSE_OK);
  
}

end
end



void sendRefresh(console *con, char ignored)
{
  kdsSend(tester,"process:refresh",con);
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
  sendRefresh(con,0);
}
void sliderg(console* con, char k)
{
  subpannel=(subpannel+1)%4;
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
   nfoSetAction(sc(MVUP),prevpid);
   nfoSetAction(sc(MVDN),nextpid);
   nfoSetAction(sc(MVLF),slidelf);
   nfoSetAction(sc(MVRG),sliderg);
   nfoSetAction(sc(DELETE),_killpid);
   nfoSetAction(sc(ENTER),viewAS);

   leave();

}

client("sys.showinfo","basic") nfoClient;
client("display","box") printClient;
client("sys.process","pidTable") pidClient;
client("sys.paging","frameViewer") pfvClient;

service("showers","default")
interface("process",{"refresh","dokill"});
end

service("sys.paging","default")
     interface("frameViewer",{"map","unmap","replace"});
end
