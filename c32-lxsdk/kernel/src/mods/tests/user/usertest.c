/* -- slang -- */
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
//#define __MODULE__
#include <api/kernel.api>
#include <api/process.api>

#include <sys/global.h>
#include <sys/kvars.h>
#include <file/program.h>
#include <mem/prog.h>
//#include <usemod.h>
#include <mem/pager2.h>
#include <syscall.h>
#include <api/process.h>
#include <sys/display.h>
#include <sys/resource.h>

#include <slang.h>

typedef enum syscodes{
  SC_PROC_EXIT,SC_PROC_OPEN,SC_PROC_CLOSE,SC_PROC_FORK,SC_PROC_THREAD,
  SC_PROC_EXEC,SC_PROC_GETPID
} syscodes;

#define WORD(a,b,c,d) a+b*256+c*65536+d*256*65536

extern char prog_end[] asm("_prog_end");
extern char prog_data[] asm("_prog_data");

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


client("sys.binterpreter","program") programClient;
client("sys.paging","spaces") spaceClient;

/**
 * Function to be called when the new address space will be created
 * roughly, we create (the most auwful way you could imagine) a new
 * process structure and then we invoque the binterpreter on a
 * memory-mapped file.
 */
void st1init(struct kMsg *m)
{
  kProcess *newProc=NULL;
  kThread *t;
  enter(DBMISC,"newspace test init");
  log(KLOG_DEBUG,0,"new address space ready, descriptor=%x",pgCurrSpace());
  sign("creating new process ...");
  anykey();
  newProc=procCreate(NULL,"userlevel demo",KPROC_USER);
  if (newProc) {
    getSysGlocals()->thread->pnfo=newProc;
    sign("got pid=%i",newProc->pid);
    sign("loading user program ...\n");
    anykey();
    /** 
     * Weird... this kdsInvoque calls a method in the void 
     * (somewhere in this module's own addresses range, but 
     *  within some strings).
     */
  sign("program local methods: %x, %x\n",programClient->methods[1],
       programClient->methods[2]);
  sign("interface methods: %x, %x\n",programClient->imp->methods[1],
       programClient->imp->methods[2]);
  anykey();
    
    kdsInvoque(programClient,2,&fakeFile);
  } else {
    log(KLOG_LOG,0,"Failed to create new process :(");
  }

  leave();
}
/*
symbols
import ("system.uptime") int *uptime;
//import ("services-var.display.banners") console *banners;
end
*/

kresClass testResourceClass;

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
	log(KLOG_DEBUG,0,"get up time response is %i",uptime);
  return uptime;
}


/***
 *  Well, we still have no console, so we just use the system console
 *  for display, and the kernel itself will now what to print.
 *  it's a kind of HelloWorld(pid, systime) system call :)
 */
int _print(console *con, kresParams *p)
{
  log(KLOG_DEBUG,0,"print to console %x",con);
  kprint("Hello World.\n");
  kprint("This is user program PID %i\n",KPARAM1(p));
  kprint("The system is up since %i\n",KPARAM2(p));
  return 0;
}

kresClass testResourceClass={
  "userlevel-test",3,_concreate,NULL,{
    (kresMethod*)_print, //!< end a process
    (kresMethod*)_getuptime, //!< create a resource handle
  }
};
/*
typedef kStatus (kresClassRegisterFct)(char *shortid,kresClass* class);

symbols
import("ksyms.kresClassRegister") kresClassRegisterFct* kresClassRegister;
end
*/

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
init()
{
  kStatus ok=FAIL;
  int f;
  struct pgSNMsg mm={PG_CLEANSPACE,st1init};


  enter(DBINIT,"userlevel::init");

  sign("program local methods: %x, %x\n",programClient->methods[1],
       programClient->methods[2]);
  sign("interface methods: %x, %x\n",programClient->imp->methods[1],
       programClient->imp->methods[2]);
  anykey();

  if (!kresClassRegister("utst",&testResourceClass) &&
      !kdsLookup(NULL,"system.resource-class.utst",NULL).ptr)
	return intleave(FAIL);

  fakeFile.filesize=prog_end - prog_data;
  ok=kdsInvoque(spaceClient,1,&mm);

  return intleave(SUCCESS);

}




// note: we should define another policy than "default" for this service!
service("sys.binterpreter","default")
	interface("program",{"check","init"});
end

