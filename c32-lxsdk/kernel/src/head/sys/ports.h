/**************************************************************
 ** Ports-access interface for message-passing               **
 **----------------------------------------------------------**
 ** Initial release: 21.01.05                                **
 **************************************************************/
#ifndef __EVENTS_PORTS_H
#define __EVENTS_PORTS_H

#include <c32/msgcodes.h>
#include <koLib/list.h>

#define NIL_KPORT  (unsigned)-1


//! tells the state of a port.
/*! we're organizing it such that stat&=~KPORT_LISTENING
 *  returns to the corresponding "busy" state ;)
 */
typedef enum kpState {
  KPORT_BUSY,       //!< this port has a thread, but it's not listening atm.
  KPORT_LISTENING,  //!< yeah! the thread that ownz port *is* listening ;)

  KPORT_INACTIVE,   //!< this port is owned, but it drops every message atm.
  /*!< this is a nice way to avoid queueing of any type when there's no
   *   purpose of receiving messages right now.
   *   While inactive, a port can be moved to another owner.
   */
  KPORT_ONLYONE =   KPORT_INACTIVE|KPORT_LISTENING,

  KPORT_GROUPBUSY,  //!< this port is part of a group.
  KPORT_GROUPLISTEN=KPORT_GROUPBUSY|KPORT_LISTENING,
  /*!< we have to look at the owner's box status to tell if the thread
   *   is actually listening, or if it hadn't got the time to dismiss
   *   GROUPLISTEN state on all the ports' group.
   */

  KPORT_INVALID,    //!< this is a free port and it shouldn't receive msg.
  KPORT_DONTUSETHIS,//!< or it'll mean "back to invalid once msg received"
} kpState;

enum kpStateMinor {
  KPORT_RECEIVING=1,
  KPORT_RECEIVED=2,
  KPORT_WAIT4MSG=4,
  KPORT_START_NEW_RECV=0xf,
  KPORT_SUBMITTING=0x10,
  KPORT_DIRECT_DEPOSIT=0x20,
  KPORT_SENDER_DEPOSIT=0x40,
  KPORT_TEMP_DEPOSIT=0x80,
  KPORT_START_NEW_SUBMIT=0xf0,
  KPORT_WERR_SEND_TO_INACTIVE=0x100,
  KPORT_WERR_NOT_ALLOWED_TO_SEND=0x200,
  KPORT_RERR_NOT_OWNER=0x1000,
};

//! a port. There's where kMsg have to go through.
typedef struct kpPort {
  unsigned state:8; // kpState
  unsigned flags:24; // extra flags for debugging
  struct kThread *owner;   //!< each non-invalid port has an owner.
  kPid allowed;   //!< we may restrict which process is allowed to send
  /*!< note that kernel-emitted messages are *always* allowed since the
   *   kernel doesn't send a message to a port unless an allowed thread
   *   asked so.
   */
  struct kHolder *pending;
} kpPort;


//! the type of holder also tells what to do at msg. acknowledgement.
enum kHolderType {
  KHOLDER_SELFOWNED,
  KHOLDER_PLEASEREPLY,
  KHOLDER_FREEHOLDER,
  KHOLDER_GROUPLISTEN,
  KHOLDER_GROUPRECEIVED,
  KHOLDER_MSGDROPPED,
};


//! a message holder (mailbox)
/*! it can be a thread-hosted holder or a pool-allocated holder.
 */
typedef struct kHolder {
    enum kHolderType type;
    struct kHolder *next;
    struct _Msg msg;
} kHolder;

// half-opaque alias to kResource containing a port. 
typedef struct kpMonitored {
  void *opaque[2];
  kPort id;
  word opak[2];
} kpMonitored;



kPort kpCreate(enum kpState);

kStatus  kpRelease(kPort);
kPort kpDefault(void);
kStatus  kpSend   (kPort, struct _Msg*);
kStatus  kpSubmit (kPort, struct _Msg*);
kPort kpSwap(kPort sendto, struct _Msg* q, kPort recvfrom, struct _Msg* r);
kpMonitored* kpRecvAny(struct koList *ports, struct _Msg *m, kPort *reply);
kPort kpReceive(kPort, struct _Msg*);
void     kpDiscardAll(kPort);
kPort kpPrepare(kPort kpid, kPid allowed);

#define kpSend0(kp, _code) ({ struct _Msg _m={code:_code}; kpSend(kp,&_m); })

#define kpSend1(kp, _code, _x1) ({ struct _Msg _m={code:_code, data:{_x1}}; kpSend(kp,&_m); })

#define kpSend2(kp, _code, _x1, _x2) ({ struct _Msg _m={code:_code, data:{_x1,_x2}}; kpSend(kp,&_m); })

#define kpSend3(kp, _code, _x1, _x2, _x3) ({ struct _Msg _m={code:_code, data:{_x1,_x2,_x3}}; kpSend(kp,&_m); })


#endif
