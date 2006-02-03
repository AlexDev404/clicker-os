/**************************************************************
 ** system resources avaialble to all programs.
 **----------------------------------------------------------**
 ** initial release: pype@30.01.06 : splitted out of resource**
 *************************************************************/
#include <sys/ports.h>
#include <koLib/setavl.h>
#include <sys/tracking.h>
#include <sys/resource.h>
@plugin "resource.pl","error.pl","list.pl"

@resource sysPort as "port" {

// well, we have a way to make it efficient. let's make it so.
#define _id __resource->extra

  private {
    @list(kpMonitored*) monitor;
  };

  create() {
    enter(DBSCALL,"kres(port)::new");

    if ((_id=kpCreate(KPORT_BUSY))==NIL_KPORT)
      errka(0,"unable to create a new port");
     /** HACK : immediately prepare and allow any process **/ 
    kpPrepare(_id,0);
    monitor=NULL;
    kaStep("port %i created",_id);
    leave();
  }

  destroy() {
    kpRelease(_id);
  }
  /**/
  method getid()  {
    enter(DBSCALL,"kres(port)::getid");
    anykey();
    return intleave(_id);
  }

  method prepare(kPid allowed) {
    enter(DBSCALL,"kres(port)::getid");
    kpPrepare(_id, allowed);
    anykey();
    return intleave(_id);
  }

  // receive a message through the port.
  /* this removes the need from "getid" and allows clients to directly
   * deal with resources slots rather than being exposed to ports IDs.
   * the port ID will still be required to _send_ data to other ports,
   * though.
   */
  method recv()  {
    KPARAM5(__params)=kpReceive(_id, (struct _Msg*) &KPARAM1(__params));
    return KPARAM0(__params);
  }

  method watch(unsigned other)  {
    kresSegment *rs=getSysGlocals()->thread->pnfo->resources;
    //  kPort other_port;

    enter(DBSCALL,"kres(port)::watch");
    if (!kresCheck(rs,other)) errka(KERR_NOENT,"wrong resource id %i",other);
    if (rs->handle[other]._class!=__resource->_class)
      errka(KERR_PARAM,"resource %i has wrong class '%s'",other,rs->handle[other]._class->id);
    monitor=lCons(rs->handle+other,monitor);
    return intleave(_id);
  }

  method unwatch(unsigned other) {
    enter(DBSCALL,"kres(port)::unwatch");
    fatal("call to unimplemented feature");
    return 0;
  }

  /* get the first message received over one of the watched ports.
   * input: 
   */
  method recvany() {
    kresSegment *rs=getSysGlocals()->thread->pnfo->resources;
    kPort replyto;
    union {
      kpMonitored *mon;
      kResource *res;
    } which;
    koList lst={next:monitor,data:__resource};
    unsigned slot;

    enter(DBSCALL,"kres(port)::recvany");

    which.mon=kpRecvAny(&lst,(struct _Msg*) &KPARAM1(__params),&KPARAM5(__params));
    slot=which.res - rs->handle;
    if (slot>rs->avl) errka(KERR_PARAM,"returned a slot which is not in the list");
    KPARAM4(__params)=slot;
    return intleave(KPARAM0(__params));

  }
    


}


  
/*    
      kresDescriptor* _newPort(kResource* kr, kresParams* p)
      {
      enter(DBSCALL,"kres(port)::new");
      if ((kr->extra=kpCreate(KPORT_BUSY))!=NIL_KPORT) {
      kpPrepare(kr->extra,0);
      sign("port %i created\n",kr->extra);
      anykey();
      kr->state=KRES_USED;
      return xleave((kresDescriptor*)SUCCESS);
      }
      else return xleave((kresDescriptor*)FAIL);
      }


      kStatus _killPort(kResource *kr)
      {
      kpRelease(kr->extra);
      return SUCCESS;
      }
*/


/*
  kresClass portResourceClass={
  "port",3,_newPort, _killPort,{
  _getid, _prepare, _recv,
  }
  };
*/
 

