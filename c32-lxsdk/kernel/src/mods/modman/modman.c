/* -- slang -- */
/*************************************************************
 ** Module Manager                                          **
 ** Should be distributed out of the kernel.                **
 **---------------------------------------------------------**
 ** This modules builds a control screen for modules loading**
 ** and unloading. A list of all available modules is built **
 ** from the informations extracted from SOSMAP(".")        **
 ** (the system directory) and the user has the opportunity **
 ** to add/remove modules at will.                          **
 **---------------------------------------------------------**
 ** To ensure good responsiveness from the system, a backend**
 ** thread is built at init and get the commands from the   **
 ** front-end (interrupt-driven) through a message queue.   **
 **---------------------------------------------------------**
 ** Last change :                                           **
 ** pype @ 28.1.4: kill threads with NOWAIT for self-kill ..**
 *************************************************************/

#include <api/kernel.api>
#include <sys/global.h>

#define __SYS__SHOWINFO_BASIC_PREFIX(x) nfo##x
#define __DISPLAY_BOX_PREFIX(x) print##x
#include <api/display.api>

#include <koLib/share.h>
#define __SYS__SCHEDULER_DEFAULT_PREFIX(x) thread##x
#include <api/kthread.api>
#include <sys/kds.h>
#include <api/sfs.h>
#include <koLib/cursor.h>
#include <slang.h>
#include "modman.h"

/*! \defgroup modmodman modules.modman
 *  Interactive pannel for loading and removing modules 
 */

/*! \addtogoup modmodman
 * @{
 */

kThread *backEnd;    //!< Processing thread
kQueue *messages;    //!< Waitqueue for messages - exceeding messages dropped
void modmanDisplay(console *con);
int pannel;          //!< display pannel we got
console *PannelConsole; //!< display console
char *status[2];

int dirsize; //!< amount of entries in the system "directory"
SFSdirentry *directory=NULL;

void modmanRefreshList();
extern char *loadfailmsg[];

client("sys.kds","module",{"load","remove"}) ModulesClient;
client("sys.files","map",{"map"}) kFilesClient;

symbols
export("services-var.sys.kds.kext.WARN")
     kStatus kextWarnings(struct kmodExtension* kext, 
			  kdefModule* def, kdsModule* mod)
{
  char row[41], *txt=kext->data, rowno;
  int len;

  printBox(PannelConsole,19,5,42,10,bigBox);
  kprintc(PannelConsole,"%C%C WARNING %C",
	  CON_GOTO(36,5), CON_COLOR(WHITE,BLACK), CON_COLOR(LGREY,BLACK));
  for (len=kext->size,rowno=6;len>40 && rowno<13;
       len-=40, rowno++, txt+=40) {
    memcpy(row,txt,40);
    row[40]=0;
    kprintc(PannelConsole,"%C%s",CON_GOTO(20,rowno),row);
  }
  if (rowno<13 && len>0) {
    kprintc(PannelConsole,"%C%s",CON_GOTO(20,rowno),txt);
  } else kprintc(PannelConsole,"%C%C<truncated>%C",
		 CON_COLOR(BLACK,LGREY), CON_GOTO(50,13),
		 CON_COLOR(LGREY,BLACK));
  kprintc(PannelConsole,"%C<no interactive cancel in this version>",
	  CON_GOTO(20,14));

  return SUCCESS;
}
end

extern int DbPid;

int strcmp(char *s1, char* s2)
{
  for(;*s1 && (*s1==*s2);s1++,s2++);
  return (*s1)-(*s2);
}


//! displays a status message.
/*! If the pannel is not active, we let the message "pending" in the
 *  status table
 */
void modmanStatus(char *message,char *extra)
{
  if (nfoTest(pannel) && PannelConsole) {
    printHline(PannelConsole,2,22,76,' ',' ',' '); //fast wipe ;)
    kprintc(PannelConsole,(extra)?"%C%s%s":"%C%s",
	    CON_GOTO(2,22),message,extra);
  }
  status[0]=message; status[1]=extra;

}

//! just loading the module
inline kStatus modmanLoad(char *n)
{
  kdsModLoadMsg* m=(kdsModLoadMsg*)n;
  return kdsInvoque(ModulesClient,0,m)==KERR_OK;
}
 
//! just removing the mod, calling the kernel ...
inline kStatus modmanRemove(char *n)
{
  kdsModLoadMsg* m=(kdsModLoadMsg*)n;
  return kdsInvoque(ModulesClient,1,m)==KERR_OK;
}

//! main loop for queued messages processing.
/*! gets a message from the queue, decode it (is it a load or
 *  a remove request?) the perform the name conversions,
 *  call the modXYZ function of kernel and refresh display
 *  Note that we have decided to "shield" the thread while
 *  calling the system so that it don't get killed too early,
 *  mainly useful when removing MODULE MANAGER itself :)
 */
void modmanEventLoop()
{
  struct kMsg m;
  log(KLOG_LOG,0,"event loop for Module Manager ready on thread %x",
      kCurrentTask());
  for(;;) {
    sign("waiting for a new message...\n");
    anykey();
    kmsgGet(messages,&m,NULL);
    log(KLOG_LOG,0,"modman:> received one message with code %i\n",m.code);
    enter(DBSUB,"modman::eventLoop");
    switch(m.code) {
    case MM_NONE:
      break;
    case MM_LOAD: {
      char *name=(char*)m.data[0];
      modmanStatus("loading ",name);
      anykey();
      threadShield();
      if (modmanLoad(name)) modmanStatus("Module load Successfull",NULL);
      else modmanStatus("Module load failed: ",
			loadfailmsg[(errno<32 || errno>64)?0:errno-32]);
      threadUnshield();
      modmanRefreshList();
      modmanDisplay(PannelConsole);
      break;
    }
    case MM_REMOVE: {
      char *name=(char*)m.data[0];
      kdsModule *mod=(kdsModule*)_kds_("system.modules",name).ptr;
      if (mod->level < 0x50) {
	log(KLOG_LOG,0,"attemp to remove a module with level %i",mod->level);
	modmanStatus("This module cannot be removed by Module Manager",NULL);
      } else {
        modmanStatus("removing ",name);
        threadShield();

        if (modmanRemove(name)) modmanStatus("Module successfully removed",NULL);
        else modmanStatus("Module remove failed: ",
			loadfailmsg[(errno<32 || errno>64)?0:errno-32]);
        if (strcmp(name,"ModuleManager")==0) {
          printHline(PannelConsole,2,22,76,' ',' ',' '); //fast wipe ;)
          kprintc(PannelConsole,"%CModule Manager removed.",CON_GOTO(2,22));
        }

        threadUnshield();
        modmanRefreshList();
        modmanDisplay(PannelConsole);
      }
      break;
    }
    default:
      log(KLOG_WARNING,0,"ModMan received an invalid command %i",m.code);
      break;
    }
    anykey();
    sign("all done\n");
    anykey();
    leave();
  }
}


int nbAvailableMods; //!< number of KMOD files detected in the directory
char **filenames; //!< pointer table to the available KMOD files
char *namestank;

//! Sweeps the "system directory" and create a table with modules names
/*! we rely on the file class to select if it's a module or not. If bad
 *  files are classified as modules, well, module loading will fail ...
 *  Opening and checking each file is meanless in a map-file-system like
 *  SOS file system.
 */
void modmanCheckDirectory()
{
  SFSdirentry *d=NULL;
  char *n=NULL;
  int i=0;

  enter(DBINIT|DBSUB,"modman::checkDirectory");
  sign("counting modules... ");
  for (d=directory;d->_class!=SFS_MAGIC('N','O','N','E');d++) {
    sign("[%ac]\n",12,d);
    anykey();
    if (d->_class==SFS_MAGIC('K','M','O','D')) nbAvailableMods++;
  }
  sign("%i KMOD files detected\n");
  sign("allocating memory...");
  namestank=kalloc(KMEM_KERNEL,nbAvailableMods*9);
  memset(namestank,0,nbAvailableMods*9);
  filenames=kalloc(KMEM_KERNEL,nbAvailableMods*sizeof(char*));
  sign("done\n");
  sign("collecting filenames");
  for (d=directory,i=0,n=namestank;d->_class!=SFS_MAGIC('N','O','N','E');d++)
    if (d->_class==SFS_MAGIC('K','M','O','D')) {
      sign(".");
      memcpy(n,d->name,8);
      filenames[i]=n;
      n+=9;i++;
    }
  sign("done\n");
  leave();
}

int nbInstalledMods;
int modSelected;
char *modnames[20];

//! updates the number and names of installed modules from KDS.
void modmanRefreshList()
{
    int i=0;
    struct xsetcursor_object *c;
    kdsBinding *b=NULL;
    kdsNamer *namer=kdsLookup(NULL,"system.modules",NULL).set;

    enter(DBNFO,"modman::refreshlist");
    sign("namer->store=%x\n",namer->store);
    sign("namer->active store class=%x\n",namer->store->active);
    sign("namer->active set = %x\n",namer->store->set);
    c=vsetMap(namer->store);

    sign("extracting from vset");
    for (i=0,b=c->_class->move(c,SET_SEEKBOF);i<20 && b;
	 i++,b=c->_class->move(c,SET_SEEKNEXT)) {
	modnames[i]=b->key.full;
	sign(".");
	}
    sign("releasing cursor\n");
    c->_class->kill(c);
    nbInstalledMods=i;
    if (modSelected>=nbInstalledMods) modSelected=nbInstalledMods-1;
    leave();
}
 
char *failmessages[]={
  "No free info pannels",
  "Cannot create a backend thread",
  "Cannot create the message queue",
};

//! perform system initialisation
/*! Well, it has been written before asynchronous modules were available,
 *  so it creates communication structures itself. Compare with the 
 *  userlevel tests pannel and you'll see what we won with _thread :)
 */ 
kStatus init()
{
  int level=0;
  enter(DBINIT,"modulemanager::init");
  //  DbPid=getSysGlocals()->thread->id;
  if (!(pannel=nfoRegister("module Manager",modmanDisplay))) goto failed;
  level++;
  sign("got pannel %i\n",pannel);
  sign("starting a new thread for event loop...");
  if (!(backEnd=threadCreate(NULL,modmanEventLoop,KT_MAKECPUSTATE,NULL)))
	goto failed;
  level++;
  sign("got %x\n ",backEnd->id);
  sign("creating a messages queue...");
  if (!(messages=kmsgNew(3,NULL,0))) goto failed;
  level++;
  messages->mode=KMSG_DROPNLOG;
  threadActivate(backEnd);
  level++;
  sign("opening directory... ");
  {
    struct kfileMsg m={name:"."};
    kdsInvoque(kFilesClient,0,&m);
    directory=m.mapped;
    dirsize=m.size;
    if (!directory) goto failed;
    log (KLOG_LOG,0,"%i entries in system directory (@%x)",dirsize,directory);
    sign("processing... ");
    modmanCheckDirectory();
    sign("closing... ");
    //  kdsInvoque(kFilesClient,1,&m);
    sign("done\n");
  }
  sign("refreshing active modules list...\n");
  modmanRefreshList();
  

  return intleave(SUCCESS);

 failed:
  log(KLOG_ERROR,0,"Unable to initialize Module Manager: %s",
      failmessages[level]);
  if (messages) kmsgKill(messages);
  if (backEnd) threadKill(backEnd->id,HYDE_SYNC);
  return intleave(FAIL);
}

//! removes all resources before leaving.
kStatus reset()
{
  if (namestank) kfree(namestank);
  if (filenames) kfree(filenames);
  if (modnames) kfree(modnames);
  if (backEnd && getSysGlocals()->thread!=backEnd) threadKill(backEnd->id,HYDE_SYNC);
  if (pannel) nfoUnregister("module Manager",pannel);
  log(KLOG_LOG,0,"module manager successfully removed\n");
  if (getSysGlocals()->thread==backEnd) threadKill(0,HYDE_NOWAIT);
  return SUCCESS;
}

int fileSelected;
int filevsmod;


//! moves within the pannel
void modmanMove(console *con, char k)
{
  int i=filevsmod?modSelected:fileSelected;
  int max=filevsmod?nbInstalledMods:nbAvailableMods;
  kprintc(con,"%C%C%s",CON_GOTO((filevsmod)?42:2,i+3),CON_COLOR(LGREY,BLACK),
	  filevsmod?modnames[i]:filenames[i]);
  switch(k) {
  case sc(MVUP): if (i>0) i--;
    break;
  case sc(MVDN):
//        log(KLOG_LOG,0,"i=%i, max=%i",i,max);
        if (i<max-1) i++;
    break;
  case sc(MVLF): filevsmod=0;
    i=fileSelected;
    break;
  case sc(MVRG): filevsmod=1;
    i=modSelected;
    break;
  }
  kprintc(con,"%C%C%s%C",CON_GOTO((filevsmod)?42:2,i+3),CON_COLOR(WHITE,BLACK),
	  filevsmod?modnames[i]:filenames[i],CON_COLOR(LGREY,BLACK));
  if (filevsmod) modSelected=i;
  else fileSelected=i;
}

//! send a request to the backend
void modmanSend(console *con, char k)
{
  if (filevsmod) {
    struct kMsg m={MM_REMOVE,{modnames[modSelected]}};
    kmsgPut(messages,&m,NULL);
  } else {
    struct kMsg m={MM_LOAD,{filenames[fileSelected]}};
    kmsgPut(messages,&m,NULL);
  }
}

//! displays again (and registers key-actions)
void modmanDisplay(console* con)
{
  int i;

  enter(DBNFO,"modman::display");
  PannelConsole=con;
  printBox(con,0,2,80,22,bigBox);
  printHline(con,0,21,80,199,182,196);
  printVline(con,40,2,19,209,193,179);
  kprintc(con,"%C Available %C Installed ",CON_GOTO(3,2),CON_GOTO(43,2));
  for (i=0;i<20;i++)
    if (i<nbAvailableMods) 
      kprintc(con,"%C%C%s",CON_GOTO(2,i+3),
	      CON_COLOR((!filevsmod && fileSelected==i)?WHITE:LGREY,BLACK),
	      filenames[i]);
  
  for(i=0;i<20;i++)
    if (i<nbInstalledMods)
      kprintc(con,"%C%C%s",CON_GOTO(42,i+3),
	      CON_COLOR((filevsmod && fileSelected==i)?WHITE:LGREY,BLACK),
	      modnames[i]);
  
  nfoSetAction(sc(MVUP),modmanMove);  
  nfoSetAction(sc(MVDN),modmanMove);  
  nfoSetAction(sc(MVLF),modmanMove);
  nfoSetAction(sc(MVRG),modmanMove);
  nfoSetAction(sc(ENTER),modmanSend);

  log(KLOG_LOG,0,"ModMan : %i available modules, %i installed",nbAvailableMods,
	nbInstalledMods);
  kprintc(con,"%C%s%s",CON_GOTO(2,22),status[0]?:"ready",status[1]?:"");

  leave();
}

/*! @} */

client("display","box") printClient;
client("sys.showinfo","basic") nfoClient;
client("sys.error","log") logClient;
client("sys.scheduler","default") threadClient;
