#include <sys/global.h>
#include <sys/events.h>
#include <sys/eclass.h>
#include <mem/cellman.h>

/*!
 * \class eMsg
 * Events messages. This has code to generate and free message objects.
 * don't forget to
 */



extern moClass cmClass;
cmControl *messages=NULL;
cmInit messagesInit = {
  KMEM_KERNEL,
  KMEM_KERNEL,
  sizeof(eMsg),
  4096,
  16
};

static eMsg* _newMsg(eId id, dword data1, dword data2) 
{
  eMsg* msg=NULL;
  enter(DBEVENT|DBALLOC,"eventMsg::eventMsg");
  if (msg=messages->new(messages)) {
    msg->id=id;
    msg->data[0]=data1;
    msg->data[1]=data2;
    sign("created event@%x = {%x(%x,%x)}",msg,id,data1,data2);
  } else seterrno(KERR_EVENT_NOMEM);
  return xleave(eMsg*,msg);
}
    
static void _disposeMsg(eMsg *m)   
{
  enter(DBEVENT|DBALLOCn,"eventMsg::~eventMsg");
  if (m)
    messages->free(messages,m);
  leave();
}

static kStatus _initMsgClass() {
  moObject *it=NULL;
  if (it=cmClass.new(&cmClass,&messagesInit)) {
    messages = (cmControl*) it->controller;
    return SUCCESS;
  }
  return FAIL;
}
