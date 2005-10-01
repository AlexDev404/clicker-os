#ifndef __C32_ERRCODES_H
#define __C32_ERRCODES_H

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
  KERR_NOTOWNER,   //!< trying to operate on an IPC item that you don't own.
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

#endif
