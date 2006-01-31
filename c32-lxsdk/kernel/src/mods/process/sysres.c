/**************************************************************
 ** system resources avaialble to all programs.
 **----------------------------------------------------------**
 ** initial release: pype@30.01.06 : splitted out of resource**
 *************************************************************/
#include <sys/ports.h>
#include <koLib/setavl.h>

@plugin "resource.pl","error.pl"

@resource sysPort as "port" {

// well, we have a way to make it efficient. let's make it so.
#define id __resource->extra

  private {
    @list(kPort) monitor;
  };

  create() {
    enter(DBSCALL,"kres(port)::new");

    if ((id=kpCreate(KPORT_BUSY))==NIL_KPORT)
      errka(0,"unable to create a new port");
     /** HACK : immediately prepare and allow any process **/ 
    kpPrepare(id,0);
    monitor=NULL;
    kaStep("port %i created",id);
    leave();
  }

  destroy() {
    kpRelease(id);
  }
  /**/
  method getid()  {
    enter(DBSCALL,"kres(port)::getid");
    anykey();
    return intleave(id);
  }

  method prepare(kPid allowed) {
    enter(DBSCALL,"kres(port)::getid");
    kpPrepare(id, allowed);
    anykey();
    return intleave(id);
  }

  // receive a message through the port.
  /* this removes the need from "getid" and allows clients to directly
   * deal with resources slots rather than being exposed to ports IDs.
   * the port ID will still be required to _send_ data to other ports,
   * though.
   */
  method recv()  {
    KPARAM5(__params)=kpReceive(id, (struct _Msg*) &KPARAM1(__params));
    return KPARAM0(__params);
  }

  method watch(unsigned other)  {
    kresSegment rs=getSysGlocals()->thread->pnfo->resources;
    kPort other_port;

    enter(DBSCALL,"kres(port)::watch");
    if (!kresCheck(rs,other)) errka(KERR_NOENT,"wrong resource id %i",other);
    if (rs->handle[other]._class!=this->class)
      errka(KERR_PARAM,"resource %i has wrong class '%s'",rs->handle[other]._class.id);
    other_port=rs->handle[other].extra;

    monitor=lCons(other_port,monitor);
    return intleave(id);
  }

  method unwatch(unsigned other) {
    enter(DBSCALL,"kres(port)::unwatch");
    fatal("call to unimplemented feature");
  }

  /* get the first message received over one of the watched ports.
   */
  method recvany() {
    enter(DBSCALL,"kres(port)::recvany");
    /* put all the designated ports in 'ready-group' mode */

    /* if any of those ports _have_ data, stop 'waiting' on them, return message
     * and push back those ports that have already been 'activated' back in 'busy-group'
     * mode.
     */

    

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
 

