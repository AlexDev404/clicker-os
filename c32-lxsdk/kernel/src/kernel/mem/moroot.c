/* -- slang -- */
/***************************************************
 ** The default Memory Class                      **
 **-----------------------------------------------**
 ** This memory class does nothing and should not **
 ** be instanciated, it just serves as a basis for**
 ** other memory classes and report faults when   **
 ** error events are not handled properly by sub- **
 ** classes.                                      **
 **-----------------------------------------------**
 ** Initial Release : pype@7.11.3                 **
 **************************************************/

#include <sys/global.h>
#include <mem/moclass.h>

static moObject *_rootNew(moClass* _class, void *params)
{
  log(KLOG_ERROR,KERR_PARAM,"cannot instanciate the root moClass");
  return NULL;
}

static kStatus _rootKill(moClass* _class, moObject *it)
{
  log(KLOG_ERROR,KERR_PARAM,"cannot kill object with root class");
  return FAIL;
}

static kStatus _rootHandler(moClass* _class, moObject *it, moMessage msg)
{
  int ok=FAIL;
  enter(DBMEM,"moRoot::Handler");

  switch(msg.code) {
  case MOMSG_VOID:
    ok=SUCCESS; break;
  case MOMSG_COMMAND...MOMSG_COMMAND+MOCMDCOUNT:
    log(KLOG_ERROR,KERR_PARAM,
	"moRoot: cannot respond to command %x on %x",msg.code, it);
    break;
  case MOMSG_QUERY...MOMSG_QUERY+MOQRYCOUNT:
    log(KLOG_ERROR,KERR_PARAM,
	"moRoot: cannot respond to query %x on %x",msg.code, it);
    break;
  case MOMSG_ERROR...MOMSG_ERROR+MOERRCOUNT:
    log(KLOG_DEBUG,0,"moRoot: catching error %x for %x",msg.code, it);
    break;
  default:
    log(KLOG_SEVERE,KERR_PARAM,"moRoot: unknown code %x for %x",msg.code,it);
    break;
  }
  return intleave(ok);
}


struct moClass moRootClass = {
  pname: "root",
  size: sizeof(struct moClass),
  mode: MOCLASS_SINGLETON,
  super:NULL,
  handler: _rootHandler,
  new: _rootNew,
  kill: _rootKill,
  implements: {
    {NULL,-1}, //!< catch all commands
    {NULL,-1}, //!< catch all queries
    {NULL,-1}, //!< catch all errors
  }
};
