/****************************************************************************
 * I/O subsystem test module.                                              **
 *-------------------------------------------------------------------------**
 * This is quite a high-level one, using services internally to interface  **
 * backend and front end. A nice programming tutorial, indeed.             **
 * We assume the "services.shower" service will have one interface for each**
 * registered info shower, having the same name for both shower pannel and **
 * backend server avoiding the risk of names collisions                    **
 *                                                                         **
 * When adding new services, please edit 'hello.idl' accordingly           **
 *-------------------------------------------------------------------------**
 * Initial Release : pype - somewhere around aug. '01                      **
 * Last changes:                                                           **
 * 25.6.3 : giving "readMBR" a try ...                                     **
 * Last Debug :                                                            **
 *   pype@15.07.03 - unlocking buffer after the MBR test is completed      **
 *   pype@15.07.03 - fixing stupid display bug.                            **
 *   pype@2.2.5 - something wrong with "move" code ...                     **
 ***************************************************************************/
@plugin "client.pl","symbols.pl"

client "timing":wakeup as ti;
using  "dev.disk":block as hdd;
using  "dev.disk":blockstream as hdds;
client "sys.showinfo":basic as nfo;
client "display":box as print;
using  "showers":iocheck as testio;

using "dev.net":packet as net ;

#include <sys/display.h>
#include <sys/showinfo.h>
#include <sys/thread.h>
#include <sys/ports.h>

char *customerror;


char* ioerrmsg[]={
  "device not found",
  "driver not found",
  "remaining device",
  "cannot map buff.",
  "cannot lock buff",
  "no device class!",

};


extern int DbMsk;
int pannel;

nfoDisplayCallback display;
kdsService *tester;

group "services.dev" {
  kdsService* import("disk") hdd;
}

group "services.dev" {
  kdsService* import("net") net;
}

/***************
** GENERAL MODULE DEFINITIONS
****************/

#define TEST_CASES 5


/*****************************************
 * whyme_t hardcoded arp test...         *
 * looking @ mobius source for this...   *
******************************************/
typedef struct
{
  byte dst[6] __attribute__((packed)) ;
  byte src[6] __attribute__((packed)) ;
  int type __attribute__((packed)) ;
} netEther __attribute__((packed)) ;

typedef struct
{
  unsigned short hardType __attribute__((packed)) ;
  unsigned short protType __attribute__((packed)) ;
  unsigned char hardSize __attribute__((packed)) ;
  unsigned char protSize __attribute__((packed)) ;
  unsigned short op __attribute__((packed)) ;
  unsigned char enetSender[6] __attribute__((packed)) ;
  unsigned long ipSender __attribute__((packed)) ;
  unsigned char enetTarget[6] __attribute__((packed)) ;
  unsigned long ipTarget __attribute__((packed)) ;
} netArp __attribute__((packed)) ;

typedef struct
{
  netEther ether __attribute__((packed)) ;
  netArp arp __attribute__((packed)) ;
} arpPacket  __attribute__((packed)) ;

static unsigned char bcast[6] = { 0xff, 0xff,  0xff,  0xff,  0xff,  0xff } ;
static unsigned char ip[4] = {0xa, 0x0, 0x0, 0x2} ;

#define RARP_OP_REQUEST      3

#define htons(n) ( (((n) & 0xFF00) >> 8) | (((n) & 0x00FF) << 8) )
/*****************************************************************************/

server "showers" {
  with thread myThread="self-owned";
  with queue  myQueue ="default";

// this is our test-server. Functions will be called to start tests.
  implements iocheck {

/************
** SERVER METHODS
** these are all the "true" tests.
*************/

    method net(void*srv, void*m) {
      arpPacket req ;
      kPort port=kpDefault();
      struct net_getStationAddr_msg smsg={} ;
      struct net_transmit_msg tmsg={} ;
      byte* addr ;
      kdsNamer *eths=NULL;

      eths=kdsLookup(NULL,"system.device.net.pci",NULL).set;
      if (!eths) {
	customerror="kds://system.device.net.pci.* not found";
	return intleave(-1);
      }

      kpPrepare(port,0);

      smsg.dev = kdsLookup(eths,"eth0.ID",NULL).i;
      tmsg.dev = smsg.dev ;

      kdsSend(net,"packet:getStationAddr",&smsg);
      addr = (byte *)smsg.addr ;

      log(KLOG_LOG,0,"testIO: StationAddr %2x:%2x:%2x:%2x:%2x:%2x",
                                     addr[0],addr[1],
                                     addr[2],addr[3],
                                     addr[4],addr[5]) ;

      req.ether.type = htons(0x8035) ;
      memcpy(&req.ether.src, addr, 6) ;
      memcpy(&req.ether.dst, bcast, 6) ;
      req.arp.hardType = htons(1) ;
      req.arp.protType = htons(0x0800) ;
      req.arp.hardSize = 6 ;
      req.arp.protSize = 4 ;
      req.arp.op = htons(RARP_OP_REQUEST) ;
      memcpy(&req.arp.enetSender, addr, 6) ;
      memcpy(&req.arp.ipSender, bcast, 4) ;
      memcpy(&req.arp.enetTarget, addr, 6) ;
      memcpy(&req.arp.ipTarget, bcast, 4) ;

      tmsg.packet = (void *)&req ;
      tmsg.length = sizeof(req) ;

      kdsSend(net,"packet:transmit",&tmsg);
      kpDiscardAll(port) ;
      return KDSE_OK ;
    }

    /** Test the timer service.
     *   the default port of the backend thread is used to receive notifications of
     *   timer expiration.
     */
    method timeout(void*s ,console* con) {

      kPort port=kpDefault();
      struct _Msg msg;

      seterrno(0);
      tiSetAfter(1000,port);
      log(KLOG_LOG,0,"timing test planned on port %i",port);
      kpReceive(port, &msg);
      kprintc(con,"%C test successful",CON_GOTO(2,22));
      log(KLOG_LOG,0,"test completed, code=%i, {%i,%i,%i}",
	  msg.code, msg.data[0], msg.data[1], msg.data[2]);
      
      return errno?errno:KERR_UNKNOWN;
    }

    /** Same kind of test as before, but requesting several notifications
     *  through the same port and waiting them all.
     */
    method timeburst(void*srv,console* con) {
      kPort port=kpCreate(KPORT_BUSY);
      struct _Msg msg;
      int i;
      
      seterrno(0);
      for (i=0;i<3;i++)
	tiSetAfter(1000*(i+1),port);
      log(KLOG_LOG,0,"burst test planned on port %i",port);
      while (i) {
	kpReceive(port, &msg);
	i--;
	log(KLOG_LOG,0,"still waiting %i msg, code=%i, {%i,%i,%i}",
	    i,msg.code, msg.data[0], msg.data[1], msg.data[2]);
      }
      kpRelease(port);
      kprintc(con,"%C test successful",CON_GOTO(2,22));

      return KERR_OK;
    }

    /** ATA disk test.
     *  we read disk device IDs in KDS and issue a "read sector" command for 
     *  each of them. Only the first sector of the disk is read, where we can
     *  find partitionning info.
     */
    method readmbr(void*s, void*m) {
      int dev[4]={},i;
      console *con=(console*) m;
      byte *sector=kalloc(KMEM_USER,2048);
      ioPagesList *pl=NULL;
      kdsNamer *disks=NULL;
      static char *names[]={
	"ide0.master.ID","ide0.slave.ID","ide1.master.ID","ide1.slave.ID"
      };
      kPort port=kpDefault();
      enter(DBIO,"read disks MBR");
      
      if (!(pl=ioBufferLock(sector, 512*4))) return intleave(FAIL);
      
      sign("locked buffer: %i pages starting with %x +%x",
	   pl->npages, pl->frames[0], pl->offset);
      anykey();

      printBox(con,22,13,36,6,smallBox);
      kprintc(con,"%C:: scanning partitions ::",CON_GOTO(28,13));
      
      disks=kdsLookup(NULL,"system.device.disk",NULL).set;
      if (!disks) {
	customerror="kds://system.device.disk.* not found";
	return intleave(-1);
      }
      
      for (i=0;i<4;i++) {
	ioError err;
	byte *sect;
	struct hdd_read_msg m={0,0,1,pl,512*i, done:port };
	
	memset(sector+512*i, 0,512);
	sect=sector+512*i;
	
	sign("now trying to resolve %s:",names[i]);
	anykey();
	dev[i]=kdsLookup(disks,names[i],NULL).i;
	sign("%i\n",dev[i]);
	
	kprintc(con,"%C%s %1x",CON_GOTO(24,14+i),names[i],dev[i]);
	kpPrepare(port,0);
	anykey();
	m.dev=dev[i];
	if ((err=kdsSend(hdd,"block:read",&m))==KDSE_OK) {
	  struct _Msg msg;
	  err=m.status;

	  kpReceive(port,&msg);
	  anykey();

	  log(KLOG_LOG,0,"read completed with status %x (target=%x)",err,sect);
	  kprintc(con,"%C%2x %2x %2x %2x %c",CON_GOTO(42,14+i),
		  sect[0x1C2], sect[0x1D2], sect[0x1E2], sect[0x1F2],
		  (sect[0x1FE]==0x55 && sect[0x1FF]==0xAA)?'A':'-');
	}
	anykey();
	
	switch(err) {
	case KERR_IO_OK:
	  kprintc(con,"%C%2x %2x %2x %2x %c",CON_GOTO(42,14+i),
		  sect[0x1C2], sect[0x1D2], sect[0x1E2], sect[0x1F2],
		  (sect[0x1FE]==0x55 && sect[0x1FF]==0xAA)?'A':'-');
	  break;
	case KERR_PARAM:
	  kprintc(con,"%C-- no mbr  --",CON_GOTO(42,14+i));
	  break;
	case KERR_HARDWARE:
	  kprintc(con,"%C--bad sector-",CON_GOTO(42,14+i));
	  break;
	case KERR_IOERROR ... KERR_IOLASTERROR:
	  kprintc(con,"%C%s",CON_GOTO(42,14+i),ioerrmsg[err-KERR_IOERROR]);
	  break;
	default:
	  kprintc(con,"%C--oops (%i)--",CON_GOTO(42,14+i),err);
	  break;
	}
	kpDiscardAll(port);
      }
      ioBufferUnlock(pl,sector, 512*4);
      kprintc(con,"%C test successful",CON_GOTO(2,22));
      return intleave(KDSE_OK);
    }

    /** ATA disk test.
     *  we read disk device IDs in KDS and issue a "read sector" command for 
     *  each of them. Only the first sector of the disk is read, where we can
     *  find partitionning info.
     */
    method readsmbr(void*s, void*m) {
      int dev[4]={},i;
      console *con=(console*) m;
      byte *sector=kalloc(KMEM_USER,16384);
      kAction action;
      kdsNamer *disks=NULL;
      static char *names[]={
	"ide0.master.ID","ide0.slave.ID","ide1.master.ID","ide1.slave.ID"
      };
      kPort port=kpDefault();
      enter(DBIO,"read disks MBR (stream)");

      printBox(con,22,13,36,6,smallBox);
      kprintc(con,"%C:: scanning partitions ::",CON_GOTO(28,13));
      
      disks=kdsLookup(NULL,"system.device.disk",NULL).set;
      if (!disks) {
	customerror="kds://system.device.disk.* not found";
	return intleave(-1);
      }
      
      {
	ksBox *box=ksCreateBox(4);
	ksWin *win=ksCreateWindow(4,KS_KERNELOWNED);
	ksAttachReader(win,box,port);
      
      

      for (i=0;i<4;i++) {
	ioError err;
	byte *sect;
	struct hdds_read_msg m={0 /*dev*/,0 /*lba*/ ,2 /*sectors*/ ,
				/*tgt*/box,512*i };
	kSetAction(&action, "testio:readsmbr");
	
	memset(sector+512*i, 0,512);
	sect=sector+512*i;
	
	sign("now trying to resolve %s:",names[i]);
	anykey();
	dev[i]=kdsLookup(disks,names[i],NULL).i;
	sign("%i\n",dev[i]);
	
	kprintc(con,"%C%s %1x",CON_GOTO(24,14+i),names[i],dev[i]);
	kpPrepare(port,0);
	anykey();
	m.dev=dev[i];
	if ((err=kdsSend(hdd,"blockstream:read",&m))==KDSE_OK) {
	  struct _Msg msg;
	  err=m.status;

/*	  kpReceive(port,&msg);*/
	  anykey();

	  log(KLOG_LOG,0,"read completed with status %x (target=%x)",err,sect);
	  kprintc(con,"%C%2x %2x %2x %2x %c",CON_GOTO(42,14+i),
		  sect[0x1C2], sect[0x1D2], sect[0x1E2], sect[0x1F2],
		  (sect[0x1FE]==0x55 && sect[0x1FF]==0xAA)?'A':'-');
	}
	anykey();
	
	switch(err) {
	case KERR_IO_OK:
	  kprintc(con,"%C%2x %2x %2x %2x %c",CON_GOTO(42,14+i),
		  sect[0x1C2], sect[0x1D2], sect[0x1E2], sect[0x1F2],
		  (sect[0x1FE]==0x55 && sect[0x1FF]==0xAA)?'A':'-');
	  break;
	case KERR_PARAM:
	  kprintc(con,"%C-- no mbr  --",CON_GOTO(42,14+i));
	  break;
	case KERR_HARDWARE:
	  kprintc(con,"%C-BAD SECTOR--",CON_GOTO(42,14+i));
	  break;
	case KERR_IOERROR ... KERR_IOLASTERROR:
	  kprintc(con,"%C%s",CON_GOTO(42,14+i),ioerrmsg[err-KERR_IOERROR]);
	  break;
/*	case KERR_IO_NODEVICE:
	  kprintc(con,"%C--no device--",CON_GOTO(42,14+i));
	  break;*/
	default:
	  kaDumpLog(&action);
	  kprintc(con,"%C--oops (%i)--",CON_GOTO(42,14+i),err);
	  break;
	}
//	kpDiscardAll(port);
	kCompleteAction();
      }
      }
      kprintc(con,"%C test successful",CON_GOTO(2,22));
      return intleave(KDSE_OK);
    }
  }
}



// note that we must avoid cyclic definition, so we can't use a "client"
// instead, we recover the service and will use "send"s
kStatus init()
{
  enter(DBINIT,"io::test");
  sign("registering display pannel\n");
  if (!(pannel=nfoRegister("iotest",display)))
    return intleave(FAIL);
  sign("looking up showers service\n");
  if (!(tester=(kdsService*)kdsLookup(NULL,"services.showers",NULL).ptr))
    errlog(KLOG_ERROR,KERR_NOENT,"cannot retrieve pager service");
  return intleave(SUCCESS);
}

void reset()
{
  enter(DBINIT,"io::~test");
  nfoUnregister("iotest",pannel);
  leave();
}

// those names will be used to send messages to our backend "server"
char *testsNames[]={
  "timeout","timeburst","readmbr","net","readsmbr",NULL
};

char *testsInfos[]={
  /* timeout */
  "Connects to the \"sys.time\" service and issue a request\0"
  "to receive an event after 10 seconds. The value of uptime:\0"
  "will be compared so that we can ensure the proper amount of\0"
  "time has elapsed. The sender process will enter the WAIT state\0"
  "until the event is received. A log entry will confirm the timeout\0\n",
  /* timeburst */
  "Connects to \"sys.time\" service and request for N timeout in a row\0"
  "This should stress the Events processing engine and see if it can deal\0"
  "with class-based prioritized events, etc.\0\n",
  /* read disk */
  "Attempt to read the MBR of ATA disks (ids located under disk.ide0.* and\0"
  "disk.ide1.*) and display what could be a partition list for those disks.\0\n",
  /* net */
  "Attempt to transmit a packet on the \"dev.net\" service.\0\n",
  "Same as READMBR, but using the 'DataStream' interface instead of IO buffers\0\n"
};








/*********************
** USER INTERFACE
**********************/

#include "../../modman/messages.c"

char *errormsg[]={
	"not enough memory",
	"no such object",
	"invalid parameter",
	"access denied: no more buffers",
	NULL
};

unsigned selected=0;


// these functions are the front-end, using SHOWINFO interface.
void justDisplay(console *con)
{
  int i;
  char *text;

  printBox(con,0,2,80,22,bigBox);
  printHline(con,0,11,80,199,182,196);
  for (i=0;i<TEST_CASES;i++)
    kprintc(con,"%C%C%s",CON_GOTO(2,i+3),
	    CON_COLOR((selected==i)?WHITE:LGREY,BLACK),
	    testsNames[i]);
  kprintc(con,"%C",CON_COLOR(LGREY,BLACK));
  for (text=testsInfos[selected],i=0;text && *text!='\n';
       text+=strlen(text)+1,i++)
    kprintc(con,"%C%s",CON_GOTO(2,12+i),text);
  printHline(con,0,21,80,199,182,196);
  kprintc(con,"%C press enter to launch a test, arrows to select",CON_GOTO(2,22));

}

void move(console *con, char k)
{
  if (k==sc(MVUP)){
    if (selected) selected--;
    else selected=TEST_CASES-1;
  } else {
    selected++;
    selected=selected%TEST_CASES;
  }
  justDisplay(con);
}


// ahah. Here we have an interresting function.
/* we just recover the current selection of test case and create a 
 * message code by catting it's name with the interface name.
 * then, we send the message :)
 */
void launch(console *con, char k)
{
  char buffer[64];
  int err;

  enter(DBMISC|DBNFO|DBINT,"testio::launch");
  strcpy(buffer,"iocheck:");
  strcpy(buffer+8,testsNames[selected]);
  kprintc(con,"%C testing ...                                   ",CON_GOTO(2,22));

  err=kdsSend(tester,buffer,con);

  switch(err){
  case KERR_OK:
	kprintc(con,"%C running test ...",CON_GOTO(2,22));
	break;
  case KDSE_METHODSCOUNT ... KDSE_NOIMP:
	kprintc(con,"%C kds error %i : %s",CON_GOTO(2,22),err,
		loadfailmsg[err-KERR_MODUNKNOWN]);
	break;
  case KERR_NOMEM ... KERR_SYMDUP:
	kprintc(con,"%C error %i : %s",CON_GOTO(2,22),err,errormsg[err-1]);
	break;
  default:
	kprintc(con,"%C failed:%s",CON_GOTO(2,22),customerror);
	break;
  }
  leave();
}

void display(console *con)
{

  justDisplay(con);
  nfoSetAction(sc(MVUP),move);
  nfoSetAction(sc(MVDN),move);
  nfoSetAction(sc(ENTER),launch);
}
