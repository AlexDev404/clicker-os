/******************************************************************
 ** ERROR SUPPORT                                                **
 **--------------------------------------------------------------**
 ** defines access to the 'errno' pseudo-variable according to   **
 ** the selected stack model (flat vs segmented). Only flat model**
 ** has been tested this far.                                    **
 ** Note that you cannot modify errno by simply affecting it,    **
 ** since it's a MACRO. use seterrno(x) instead of errno=x.      **
 **--------------------------------------------------------------**
 ** Please read T-CUP about functions fail handling before playin**
 ** with __FAIL_LEAVE and __FAIL_RETURN (NYW)                    **
 **--------------------------------------------------------------**
 ** Initial release : pype, about april '01                      **
 ** Last change: pype - 19.09.01 - english comments              **
 ** pype - 21.01.03 - don't change "errno" with err(0).          **
 ** pype - 21.04.02 - support for C++ inclusion                  **
 ** pype - 01.10.03 - introduce KERR_INUSE                       **
 ******************************************************************/


#ifndef __ERROR_H
#define __ERROR_H

#include <glocals.h>

//! encoding of log priorities ...
/*! for now, this is just for messages tagging, but in a near future, 
 *  we should allow filtering (with a more evoluted log server :)
 */
typedef enum kErrlevel {
  KLOG_CONT=-1,    //!< KLOG_LOG, but simply continuing previous entry
  KLOG_PANIC=0,    //!< This is reserved for system crash reports.
  KLOG_SEVERE,     //!< used to report a dangerous condition 
  KLOG_SECURITY,   //!< will be used to report security warnings
  KLOG_ERROR,      //!< used to report abnormal conditions like bad parameters
  KLOG_WARNING,    //!< reports some internal weirdness
  KLOG_LOG,        //!< just adds an entry in the log
  KLOG_DEBUG,      //!< if you're lost in enter/signs/leaves ...
} kErrlevel;

typedef enum kError {
  //--- generic errors  --------
  KERR_UNKNOWN=-1,
  KERR_OK=0,   //!< no error
  KERR_NOMEM,  //!< (1) not enough memory to perform requested operation
  KERR_NOENT,  //!< (2) unknown object
  KERR_PARAM,  //!< (3) invalid parameter
  KERR_NOBLOCK,//!< (4) access denied (buffers full in non-blocking mode)
  KERR_DENIED, //!< (5) access denied (for security reasons)
  KERR_MCODE,  //!< (6) invalid resource method id.
  KERR_STARVE, //!< (7) some resources are exhausted
  KERR_FORMAT, //!< (8) some external file has not the appropriated format.
  KERR_HARDWARE, //!< (9) hardware command went bad
  KERR_INUSE,  //!< (10) attempt to allocate something already in use.
  KERR_NOTYET,  //!< (11) the function has not been implemented yet.
  KERR_INTERNAL,//!< (12) some internal structure entered an invalid state.
  KERR_STRTOOLONG, //!< (13) kprint aborted.
  //--- naming errors ------------
  KERR_SYMDUP=16, //!< duplicate symbol definition
  KERR_SYMREG, //!< symbol registration failure
  KERR_SYMMISS, //!< mandatory symbol missing or having a wrong type
  //--- modules errors  -----------
  KERR_MODUNKNOWN=32, //!<                      (see sys/module.h)
  //---- erreurs KDS (cf KDSE_...). ----
  KERR_KDS=48, //!< (see sys/kds.h)
  //---- memory management errors ----
  KERR_GDTREQ=64, //!< attempt to build a GDT resource in local table
  KERR_LOCK,
  //---- IPC errors ------------------
  KERR_BADPORT=80, //!< target port cannot receive messages
  KERR_STREAM_WINSIZE,
  KERR_STREAM_BOXSIZE,
  KERR_STREAM_NORECEIVER,
  KERR_STREAM_NOWRITER,
  //---- multitasking errors (0x60..0x7f) ----
  KERR_PROC=96, //!< (see sys/process.h and sys/thread.h)
  //---- i/o subsystem errors (0x80 .. 0xff) ----
  KERR_IOERROR=128, //!< (see sys/io.h)
  KERR_IOLASTERROR=255,
} kError;




#ifndef __FLAT_STACK__
static __inline__ 
//!< get address of errno variable in segmented model (NYT)
kError *_errno()
{
  kError *ret;
  asm volatile("movl %%ss:0xfffffff8,%0; movl (%0),%0":"=r"(ret));
  return ret;
}

//! translate a 'stack address' to a 'data address' in seg. model (NYT)
static __inline__
void *s2l(void *x)
{
  void *ret;
  asm volatile("addl %ss:0xfffffffc,%0":"=r"(x):"0"(ret));
  return ret;
}

#define errno *_errno()
#define seterrno(x) *_errno()=x
#else 

#define errno geterrno()
static __inline__
//! reads the content of errno variable in flat model
kError geterrno()
{
  return (kError) getGlocals()->__errno;
}

//! changes errno content, flat model
static __inline__
void seterrno(kError x)
{
  getGlocals()->__errno=x;
} 
#endif

/********************************************************************
 ** err(x), errsign(x) and errlog(x) pseudo-instruction must be
 ** usable as a single-instruction, even as the component of an 
 ** if-then-else instruction (which does not tolerate empty instruction
 ** ';' between the "if" part and the "else" part. 
 ** therefore the do { operations } while(0) structure.
 ********************************************************************/

#define __FAIL FAIL

//! changes "errno" then exit the function returning 'FAIL'
/*! __FAIL_LEAVE allows type override by redefining it in a function;
 *  still need a more handsome way to do this.
 *  You can 'hook' function exit by redefining __FAIL_RETURN(x) into
 *  {status_variable = x ; goto fail_label} to add fail recovery code
 *  (exception-like, but more awful ;)
 */
#define err(x) do { if (x) seterrno(x); __FAIL_RETURN (__FAIL_LEAVE(__FAIL));} while(0)

//! same as err(x), but combined with a message output
#define errsign(x,fmt,args...) do { sign(fmt, ## args); err(x);} while(0)

#ifndef __EXPORTS_C
//! invoques sys.error:log.log
/*! Adds a message in kernel's log if 'code' is not 0, it will 
 *  set errno as a side effect.
 */
void log(kErrlevel lvl, kError code,char *format,...);
//! starts a backtrace. 1st argument is entry point (either void* or dword)
void logBackTrace();
#endif

//! changes "errno", and add record in kernel log, then fail the function
#define errlog(l,c,f, args...) do { log(l,c,f, ## args); err(c);} while(0)

#define errka(c,f, args...) do {if(c) seterrno(c); kaStep(f, ## args); __FAIL_RETURN (__FAIL_LEAVE(FAIL)); } while (0)

#define errkancel(c,f, args...) do {if(c) seterrno(c); kaStep(f, ## args); kCancelAction(); __FAIL_RETURN (__FAIL_LEAVE(FAIL)); } while (0)

#define __ERRVAR

#endif
