/*****************************************************************
 ** This modules adds the user-level support to the microkernel **
 **-------------------------------------------------------------**
 ** UserLevel is provided by the way of a program loader for the**
 ** default program class and a set of memory objects to support**
 ** it.                                                         **
 **-------------------------------------------------------------**
 ** Initial release: 18.08.01 - second reality                  **
 ** Last Change : 27.10.01 - support system calls from userlevel**
 *****************************************************************/
@plugin "client.pl","symbols.pl"

client "sys.binterpreter":program as program;
client "sys.paging":space as space;

#include <sys/kvars.h>
#include <file/program.h>
#include <mem/prog.h>
#include <syscall.h>
#include <sys/display.h>
#include <sys/resource.h>

typedef enum syscodes{
  SC_PROC_EXIT,SC_PROC_OPEN,SC_PROC_CLOSE,SC_PROC_FORK,SC_PROC_THREAD,
  SC_PROC_EXEC,SC_PROC_GETPID
} syscodes;

#define WORD(a,b,c,d) a+b*256+c*65536+d*256*65536

extern char prog_end[] asm("_prog_end");
extern char prog_data[] asm("_prog_data");

kport_id parent_port;

int fakeFail()
{
   return -1;
}

/* how do we read the memory-mapped file ?? */
int fakeRead(sfsFileImage *img, sfs_offset start, ulong size, void *to)
{
   enter(DBFILE,"fakeFile::read");
   sign("read [%x .. %x[ from pseudo-file %x (size=%x)\n",
	start,start+size, img, img->filesize);
   if (start+size > img->filesize) return intleave(-1);
   sign("memcpy ...");
   memcpy(to,img->buffer+start,size);
   sign("copied: [%ac]\n",size,to);
   anykey();

   sign("done\n");
   return intleave(size);
}

sfsImageClass fakeFileClass={
   fakeRead,fakeFail,fakeFail
};

sfsFileImage fakeFile={
   _class:&fakeFileClass, buffer:prog_data
};





/**
 * Function to be called when the new address space will be created
 * roughly, we create (the most auwful way you could imagine) a new
 * process structure and then we invoque the binterpreter on a
 * memory-mapped file.
 */
kStatus st1init(struct kMsg *m)
{
  kProcess *newProc=NULL;
  //  kThread *t;
  /*
    skiplevel=-1;
    DbPid=kCurrentTask();
  */
  enter(DBMISC,"newspace test init");
  anykey();
  log(KLOG_DEBUG,0,"new address space ready, descriptor=%x",pgCurrSpace());

  newProc=procCreate(NULL,"loader",KPROC_USER);
  if (newProc) {
    getSysGlocals()->thread->pnfo=newProc;

    programInit(&fakeFile);
  } else {
    log(KLOG_LOG,0,"Failed to create new process :(");
  }

  return intleave(SUCCESS);
}


struct testResourceClass {
  kresClass _;
  kresMethod* methods[4];
} testResourceClass;


//! code to create a console resource
/*! Seems to be buggy, though
*/
kresDescriptor* _concreate(kResource* res, kresParams *p)
{
   console *con=kalloc(KMEM_USER,sizeof(console));

   con->base=banners[0].base + getSysGlocals()->thread->pnfo->pid*4;
   con->limit=con->base+4*(banners[0].pitch);
   con->currpos=con->base;
   con->pitch=banners[0].pitch;
   con->nbrows=4;
   con->color=LGREY;

   res->descr=con;
   res->state=KRES_USED;

   return con;
}

kStatus _conkill(kresDescriptor *d)
{
  kfree(d);
  return SUCCESS;
}

/* what time is it, kernel ? */
int _getuptime(console *con, kresParams *p)
{
  //  log(KLOG_DEBUG,0,"get up time response is %i",uptime);
  return uptime;
}

/***
 *  Well, we still have no console, so we just use the system console
 *  for display, and the kernel itself will now what to print.
 *  it's a kind of HelloWorld(pid, systime) system call :)
 */
int _print(console *con, kresParams *p)
{
  //  log(KLOG_DEBUG,0,"print to console %x",con);
  kprint("%s\n",userAddress(0,KPARAM1(p),KPARAM2(p),0));
  return 0;
}

int _createPort(console *con, kresParams *p)
{
  parent_port=kpCreate(KPORT_BUSY);
  log(KLOG_DEBUG,0,"created port %i",parent_port);
  return parent_port;
}

int _retrievePort(console *con, kresParams *p)
{
  log(KLOG_DEBUG,0,"getting parent's port (%i)",parent_port);
  return parent_port;
}

//! Module initialisation.
/*! we first register the resource class "User TeST" - or at least check
 *  it's already there - and then we start a user process running the
 *  embedded program.
 *  Note that until we can kill a process, we must keep the resource class
 *  available because the running thread will continue using it ...
 *--
 *  TODO: make a clean reset. For now, launching another module after having
 *  removed this one will surely crash the running demo threads.
 */
kStatus init()
{
  enter(DBINIT,"userlevel::init");
  testResourceClass=(struct testResourceClass){
    _:{ "userlevel-test",5,_concreate,NULL},
    methods:{
      (kresMethod*)_print,
      (kresMethod*)_getuptime,
      (kresMethod*)_createPort,
      (kresMethod*)_retrievePort,
    }
  };
  
  if (!kresClassRegister("uts2",(kresClass*)&testResourceClass) &&
      !kdsLookup(NULL,"system.resource-class.uts2",NULL).ptr)
    return intleave(FAIL);
  
  fakeFile.filesize=prog_end - prog_data;
  sign("ready to invoque spaceClient[1]");
  anykey();
  return intleave(spaceCreate(PG_CLEANSPACE,st1init));

}





