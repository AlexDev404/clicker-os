/* -- slang -- */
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
#include <sys/global.h>

#define __SYS__ERROR_LOG_PREFIX(x) log##x
#define __SYS__ERROR_LOGCONTROL_PREFIX(x) log##x
#include <api/display.api>
#include <slang.h>
#include <sys/error.h>
#include <sys/svcstruc.h>
#include <sys/mutex.h>
#include <sys/thread.h>
#include <sys/sos.h>


/*console logCon={
  (char*)0xba0a0,(char*)0xbaf00,NULL,
  160,23,LGREY
  };*/


int logEntry;
symbols
export("system.uptime") int uptime;
group("services-var.error")
     export("logcon")
     console logCon=CONSOLE(2,1,24,LGREY);
end
end

int logLevel=KLOG_DEBUG;

char *logClass[]={
  "\x2\x8c""X_x GuRu x_X: \x2\x7",
  "\x2\x8f""SEVERE ERROR: \x2\x7",
  "\x2\x8f""SECURE GUARD: \x2\x7",
  "\x2\x0f""ERROR: \x2\x7",
  "Warning: ",
  "",
  "\x2\x08",
};

extern int nestedexc;

server("microKernel","sys.error")
_open_ _logOpen() { 
  kprintc(&logCon,"Starting Log ...\n"); 
  log(KLOG_LOG,KERR_OK,"Kernel Log self-testing %i %i %i ...",1,2,3);
  log(KLOG_LOG,KERR_OK,"test successful.");
  kprint("\nLog system ready: use SHIFT+F3 to view the system log\n");
  return SUCCESS;
}
implements("log")

//! write a record in error log
method("log") _log(void *s, register struct log_log_msg *m)
{
  int j=(int)&logCon;
  register sysGlocals *sg=getSysGlocals();
  register int* p;
  int start;

  if (!nestedexc)
    kprintc(&(banners[2]),"%Clog %x, err %i : [%s]",
	    CON_GOTO(0,0),logEntry,errno,m->format);

  if (m->lvl <= logLevel) {

    kprintc(&logCon,"%C%4x (%4x, %i):> %s",
	    CON_COLOR(LGREY,BLACK),
	    logEntry,kCurrentTask(),uptime,logClass[m->lvl]);
    /* kprintc should have handled null sg->dsp_buffer */
    p=&(sg->dsp_ptr);
    start=sg->dsp_ptr++;
    
    sg->dsp_buffer[(*p)++]=CON_SWITCH;
    (*p)+=sizeof(int);
    memcpy(sg->dsp_buffer+(*p)-sizeof(int),&j,sizeof(int));
    __kprint_internal(m->args,m->format,NULL);
    sg->dsp_buffer[(*p)++]=0;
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
method("backtrace") _bt(void *s,dword *ebp){
  int i;
  struct log_log_msg m={KLOG_LOG,0,"backtrace:",NULL};
  dword lastebp=0;

  _log(NULL,&m);
  if (!ebp) asm volatile ("mov %%ebp,%0":"=g"(ebp));
  for (i=0;i<16 && (dword)ebp>0x10000 && *(ebp+1) && ((dword)ebp>lastebp);i++) {
#ifdef __LOG_SHOWS_STACK__
    kprintc(&logCon,"(%x, eip=%x)",ebp,*(ebp+1));
#else
    kprintc(&logCon,"(%x)",*(ebp+1));
#endif
    lastebp=(dword)ebp;
    if (lastebp==0xffffffff) break;
    ebp=(dword*)*ebp;
  }
  kprintc(&logCon,"\n");
  return KDSE_OK;
}

method("actionDiscarded") _ad(void*s, struct log_actionDiscarded_msg *m) 
{
  log(KLOG_DEBUG,0,"%s %s completed",
      m->action->_class?:"<class>", m->action->pname?:"<action>");
  return KDSE_OK;
}

method("actionCancelled") _ac(void *s, struct log_actionCancelled_msg *m) 
{
  log(KLOG_SEVERE,0,"%s %s cancelled",
      m->action->_class?:"<class>", m->action->pname?:"<action>");
  return KDSE_OK;
}
end


implements("logcontrol")
method("setLevel") _logSetLevel(void *s, struct log_setLevel_msg *m)
{
  logLevel=m->lvl;
  return KDSE_OK;
}

method("getLevel") _logGetLevel(void *s, struct log_getLevel_msg *m)
{
  m->lvl=logLevel;
  return KDSE_OK;
}

end // interface log
end // server

extern kdsClient initialLogClient;
client("sys.error","log") logClient=&initialLogClient;

kMutex logLock;

// the client stub...
symbols
export("ksyms.log")
//! writes an error message in the kernel's log (stellar date ... :)
/*! \ingroup KPI
 *  This is just a wrapper function to the log service, but though there
 *  is no reason to re-implement it everywhere :)
 */
void log(kErrlevel lvl, kError code,char *format,...)
{
  va_list args;
  logLogMsg m;
  va_start(args,format);
  kSysLock(&logLock);
  if (code) seterrno(code);
  m=(logLogMsg){lvl,code,format,args};
  kdsInvoque(logClient,1,&m);
  kSysUnlock(&logLock);
}
end

void logBackTrace(dword *ebp)
{
  _bt(NULL,ebp);
}
