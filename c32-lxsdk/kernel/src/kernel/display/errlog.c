/*******************************************************************
 ** Error Log                                                     **
 **---------------------------------------------------------------**
 ** system errors log. Those errors are display on SHIFT+F3 console*
 ** Defined as a service so that we can overload it when files    **
 ** will become available                                         **
 **---------------------------------------------------------------**
 ** Initial release : 18.03.01                                    **
 ** Last change: 28.03.01 : log the "uptime" with messages        **
 **              17.04.01 : sysLocks to avoid conflict with log use*
 ** 29.10.01 : added some log classes like "DEBUG" and "SECURITY" **
 ** 10.11.01 : Added a control of displayed log level.            **
 **                                                               **
 ** Last debug:                                                   **
 ** 3.7.3 : make sure the logBackTrace will not raise GPF.        **
 *******************************************************************/
@plugin "client.pl","symbols.pl"

#define __PARANOIA__

#include <sys/global.h>

extern struct kdsClient initialLogClient;
client "sys.error":log as log=&initialLogClient;
client "sys.error":logcontrol as logctl;

#include <sys/mutex.h>
#include <sys/thread.h>
#include <sys/sos.h>


int logEntry;
group "system" {
  int public uptime;
}
group "services-var.error" {
  console export("logcon") logCon=CONSOLE(2,1,24,LGREY);
}


int logLevel=KLOG_DEBUG;

char *logClass[]={
  "\x2\x8c""@_@ GuRu @_@: \x2\x7",
  "\x2\x8f""SEVERE ERROR: \x2\x7",
  "\x2\x8f""SECURE GUARD: \x2\x7",
  "\x2\x0f""ERROR: \x2\x7",
  "\x2\x0e""Warning: \x2\x7",
  "",
  "\x2\x08",
  "\x2\x08",
};

extern int nestedexc;

server "sys.error" {
  on open() { 
    enter(DBMAIN,"sys.error::open()");

    kprintc(&logCon,"Starting Log ...\n"); 
    anykey();
    log(KLOG_LOG,KERR_OK,"Kernel Log self-testing %i %i %i ...",1,2,3);
    log(KLOG_LOG,KERR_OK,"test successful.");
    kprint("\nLog system ready: use SHIFT+F3 to view the system log\n");
    return intleave(SUCCESS);
  }
  
  implements log {
    //! write a record in error log
    method log(void *s, message m) {
      int j=(int)&logCon;
      register sysGlocals *sg=getSysGlocals();
      register int* p;
      int start;
#ifdef __PARANOIA__      
      if (!nestedexc)
	kprintc(&(banners[2]),"%Clog %x, err %i : [%s]",
		CON_GOTO(0,0),logEntry,errno,m->format);
#endif      
      if (m->lvl <= logLevel) {

	if (m->lvl!=KLOG_CONT)
	  kprintc(&logCon,"%C%4x (%4x, %i):> %s",
		  CON_COLOR(LGREY,BLACK),
		  logEntry,kCurrentTask(),uptime,logClass[m->lvl]);

	/* kprintc should have handled null sg->dsp_buffer */
	p=&(sg->dsp_ptr);
	start=sg->dsp_ptr++;
	
	sg->dsp_buffer[(*p)++]=CON_SWITCH;
	(*p)+=sizeof(int);
	memcpy(sg->dsp_buffer+(*p)-sizeof(int),&j,sizeof(int));
	kformat(m->args,m->format,NULL);
	sg->dsp_buffer[(*p)++]=0; // should no longer be required
	SOS_print(sg->dsp_buffer+start+1);
	*p=start;
	
	kprintc(&logCon,"\n");
	logEntry++;
      }
      return KDSE_OK;
    }

    //! display a stack backtrace starting at EBP
    /*! rules for stopping the backtrace are :
     *  - more than 10 entries have been displayed
     *  - the "next frame" pointer is null
     *  - the instruction pointer (return address) is null
     *  - the "next frame" is not a previous stack frame
     */
    method backtrace(void *s, message m){
      int i;
      struct log_log_msg lm={KLOG_LOG,0,"backtrace:",NULL};
      dword lastebp=0;
      
      _log_log(NULL,&lm);
      if (!m->ebp) asm volatile ("mov %%ebp,%0":"=g"(m->ebp));
      for (i=0;i<16 
	     && (dword)m->ebp>0x10000 // don't follow NULL pointer
	     && ((dword)m->ebp&3)==0  // unaligned pointers are bad news
	     && *(m->ebp+1)>0x1000    // NULL code pointer are bad news
	     && ((dword)m->ebp>lastebp)// and we should have growing addresses.
	     ;i++) {
#ifdef __LOG_SHOWS_STACK__
	kprintc(&logCon,"(%x, eip=%x)",m->ebp,*(m->ebp+1));
#else
	kprintc(&logCon,"(%x)",*(m->ebp+1));
#endif
	lastebp=(dword)m->ebp;
	if (lastebp==0xffffffff) break;
	m->ebp=(dword*)*m->ebp;
      }
      kprintc(&logCon,"\n");
      return KDSE_OK;
    }

    method actionDiscarded(void*s, message m) {
      log(KLOG_DEBUG,0,"%s %s completed",
	  m->action->_class?:"<class>", m->action->pname?:"<action>");
      return KDSE_OK;
    }

    method actionCancelled(void *s, message m) {
      log(KLOG_SEVERE,0,"%s %s cancelled",
	  m->action->_class?:"<class>", m->action->pname?:"<action>");
      return KDSE_OK;
    }
  }

  implements logcontrol {
    method setLevel(void *s, message m) {
      logLevel=m->lvl;
      return KDSE_OK;
    }

    method getLevel(void *s, message m) {
      m->lvl=logLevel;
      return KDSE_OK;
    }
  }
}



kMutex logLock;

// the client stub...
group "ksyms" {

//! writes an error message in the kernel's log (stellar date ... :)
/*! \ingroup KPI
 *  This is just a wrapper function to the log service, but though there
 *  is no reason to re-implement it everywhere :)
 */
  void public log(kErrlevel lvl, kError code,char *format,...)
    {
      va_list args;
      //      log_log_msg m;
      va_start(args,format);
      kSysLock(&logLock);
      if (code) seterrno(code);
      logLog(lvl,code,format,args);
      //      m=(log_log_msg){lvl,code,format,args};
      //      kdsInvoque(logClient,1,&m);
      kSysUnlock(&logLock);
    }
}

void logBackTrace(dword *ebp)
{
  struct log_backtrace_msg m={ebp};
  _log_backtrace(NULL,&m);
}
