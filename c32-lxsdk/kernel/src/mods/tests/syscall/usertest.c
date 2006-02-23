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
@plugin "client.pl","symbols.pl","resource.pl"

client "sys.binterpreter":program as program;
client "sys.paging":space as space;

using "dev.display":modes as videomodes;
using "dev.input":pointing as inpoint;
using "sys.error":log as errlog;

#include <sys/kvars.h>
#include <file/program.h>
#include <mem/prog.h>
#include <syscall.h>
#include <sys/display.h>
#include <sys/resource.h>
#include <sys/streams.h>
#include <sys/ports.h>

extern char prog_end[] asm("_prog_end");
extern char prog_data[] asm("_prog_data");

kPort parent_port;
ksWin *myWin;
kPort myPort;
int has_listener=0;
ksBox *myBox;
unsigned avlbytes;
unsigned logno;
unsigned char *buffer;
unsigned prepared;


#define USTR_DATA 0x1337da7a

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

@resource test as "uts2" {
  private {
    console con;
    /*struct testResourceClass {
      kresClass _;
      kresMethod* methods[4];
      } testResourceClass;
    */
  };

//! code to create a console resource
/*! Seems to be buggy, though
 */
//kresDescriptor* _concreate(kResource* res, kresParams *p)
  create() {
    con.base=banners[0].base + getSysGlocals()->thread->pnfo->pid*4;
    con.limit=con.base+4*(banners[0].pitch);
    con.currpos=con.base;
    con.pitch=banners[0].pitch;
    con.nbrows=4;
    con.color=LGREY;
  }
  
    /*kStatus _conkill(kresDescriptor *d)
      {
      kfree(d);
      return SUCCESS;
      }
    */

    /***
     *  Well, we still have no console, so we just use the system console
     *  for display, and the kernel itself will now what to print.
     *  it's a kind of HelloWorld(pid, systime) system call :)
     */
  method print(@user(char*) message) {
    //  log(KLOG_DEBUG,0,"print to console %x",con);
    kprint("%s\n",/*userAddress(0,KPARAM1(p),KPARAM2(p),0)*/ message);
    return 0;
  }

  
  /* what time is it, kernel ? */
  //int _getuptime(console *con, kresParams *p)
  method getuptime() {
    return uptime;
  }
  
  
  //int _createPort(console *con, kresParams *p)
  method createPort() {
    parent_port=kpCreate(KPORT_BUSY);
    log(KLOG_DEBUG,0,"created port %i",parent_port);
    return parent_port;
  }
  
  //int _retrievePort(console *con, kresParams *p)
  method retrievePort() {
    log(KLOG_DEBUG,0,"getting parent's port (%i)",parent_port);
    return parent_port;
  }

  
  /* UGLY. we should have some way to export this more cleanly */
  struct __kr_kernelStream_private     {
    kPort port ;
    ksBox * box ;
    ksWin * win ;
    unsigned mode ;
  }
    ;

  // write system identification on a stream whose slot is given here.
  method uname(unsigned strm_resource) {
    kresSegment *ks = getSysGlocals()->thread->pnfo->resources;
    kResource *strm = kresRetrieve(ks,strm_resource, 
				   kdsLookup(NULL,"system.resource-class.STRM",NULL).ptr);
    ksBox *box;
    ksWin *win;
    
    enter(DBSCALL,"utst::uname");

    if (strm) box=((struct __kr_kernelStream_private*)strm->descr)->box;
    else errka(0,"didn't retrieved the 'STRM' resource to attach to");
    if (!(win=ksCreateWindow(3,KS_KERNELOWNED)))
      errka(0,"couldn't create kernel-side window");

    sign("attaching window@%x to box@%x\n",win, box);
    if (!ksAttachWriter(win,box,NIL_KPORT))
      errka(0,"couldn't attach kernel-side window");
    if (ksPrepare(box, win,0,1)!=1)
      errka(0,"couldn't prepare kernel-side window");
    
    /** we now have stream buffer prepared at ksWin->vaddr.
     *  let's write some stuff there ...
     */ 
    sign("ready to write message ...");
    anykey();

    {
      char* WritePtr=a2l(win->vaddr);
      unsigned mlen=kprints(WritePtr,2*PG_SIZE,
	      "running %s %i.%i.%i\n",
	      kdsLookup(NULL,"system.name",NULL).str,
	      kdsLookup(NULL,"system.version",NULL).i,
	      kdsLookup(NULL,"system.evolution",NULL).i,
	      kdsLookup(NULL,"system.release",NULL).i);
      if (!(ksSubmit(box,win,1)))
	errka(0,"unable to submit message");
      if (!(kpSend1(box->receiver,0 /* DATA SENT */, mlen)))
	errka(0,"unable to send lenght to port");
    }

    // hehe ... en remappant 0xbA000 et 0xbb000 sur mes pages,
    // le programme aura acc,Ah(Bs ,A`(B tout ce qui est ,Ai(Bcrit sur log
    // et showinfo :P
    win->vaddr=0xba000;
    ksPrepare(box,win,1,2);
    memset(a2l(win->vaddr),0,2*PG_SIZE);
    ksSubmit(box,win,2);

    /* we should detach writer now ... */
    return intleave(1);
  }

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
@init {
  enter(DBINIT,"userlevel::init");

  fakeFile.filesize=prog_end - prog_data;
  sign("ready to invoque spaceClient[1]");
  anykey();
  return intleave(spaceCreate(PG_CLEANSPACE,st1init));

}





