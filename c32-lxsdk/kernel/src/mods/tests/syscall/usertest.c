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

char *logLevels[]={
  "X_x ", // panic
  "#_# ", // severe
  "@_@ ", // security
  ">_< ", // error
  "O_o ", // Warning
  "^_^ ", // log
  "'.' ", // debug
  "-.- ", // debuglog
};

#define USTR_DATA 0x1337da7a

/** note: we're lacking something to 'share' the thread running a 
 *    server with 'something else', like the connections management
 *    here ...
 *    as a result, we will 'test' the port on which connexions are
 *    expected everytime a new log message pops in.
 */

server "sys.error" {
  with thread myThread="kernal";
  with queue  myQueue= "default";
  implements log {
    method log(void *s, message m) {
      unsigned mbytes;
      /* see if we have a incoming connection and accept it */
      enter(DBSCALL,"user-level log wrapper");
      if (!has_listener && 
	  kpProbe(myPort) && 
	  (myBox=ksAccept(myWin,myPort,KS_WRITER))) {

	/* ToDo: we should set up the writing window to be 'non-blocking',
	   especially to ensure that we'll get what we can out of 'Prepare',
	   but certainly don't wait for the reader to return pages.
	 */

	sign("we have a log listener on port %i",myBox->receiver);
	has_listener=1;
	// map the full 16K as a start.
	prepared=ksPrepare(myBox,myWin,0,4);
	avlbytes=prepared*PG_SIZE;
	buffer=a2l(myWin->vaddr);
	sign("prepared %iK of swindow @%x",myWin->vaddr,prepared*4);
      }
      
      if (has_listener) {
	if (prepared<4) {
	  prepared=ksPrepare(myBox,myWin,0,4); 
	}
      
	// increment the messages count so that we can inform
	// the listener he missed something because of too small
	// channel (or too slow reading)
	logno++;
	mbytes=ktellsize(m->args,m->format);
	sign("%i bytes of log message #%i to be written",mbytes,logno);
	if (mbytes<avlbytes) {
	  unsigned start=4*PG_SIZE-avlbytes;
	  unsigned last_submitted=start/PG_SIZE;
	  unsigned last_used=(start+mbytes)/PG_SIZE;
	  
	  /* now format the message in the buffer ... */
	  kformat(m->args,m->format,buffer+start);
	  if (last_submitted != last_used) {
	    struct _Msg dm={ .code=USTR_DATA,
			     .data={mbytes,logno}
	    };
	    
	    sign("submit(%i); prepare(%i,%i)",last_used+1-last_submitted,
		 last_used,4);
	    ksSubmit(myBox,myWin,last_used+1-last_submitted);
	    prepared=ksPrepare(myBox,myWin,last_used,4);
	    kpSend(myBox->receiver,&dm);
	    if (prepared>=0) avlbytes=prepared*4;
	  }
	  sign("adjusting 'start' position: %x -> %x",start+mbytes,
	       (start+mbytes)%PG_SIZE);
	  avlbytes-=((start+mbytes)%PG_SIZE);
	  sign("now %i bytes available for further messages",avlbytes);
	}
      }
      return 0;
    }
    method backtrace(void *s, message m) {
      return 0;
    }
    method actionCancelled(void *s, message m) {
      return 0;
    }
    method actionDiscarded(void *s, message m) {
      return 0;
    }
    
  }
  on open() {
    myWin=ksCreateWindow(4);
    myPort=kpCreate(KPORT_BUSY);
    return SUCCESS;
  }
}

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
  /*  testResourceClass=(struct testResourceClass){
      _:{ "userlevel-test",5,_concreate,NULL},
      methods:{
      (kresMethod*)_print,
      (kresMethod*)_getuptime,
      (kresMethod*)_createPort,
      (kresMethod*)_retrievePort,
      }
      };
  */
  /*  if (!kresClassRegister("uts2",(kresClass*)&testResourceClass) &&
      !kdsLookup(NULL,"system.resource-class.uts2",NULL).ptr)
      return intleave(FAIL);
  */

  //threadCreate(listen_stream_cx);
  
  fakeFile.filesize=prog_end - prog_data;
  sign("ready to invoque spaceClient[1]");
  anykey();
  return intleave(spaceCreate(PG_CLEANSPACE,st1init));

}





