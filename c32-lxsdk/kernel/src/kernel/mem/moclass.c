
#define __MEMOBJ_C
/********************************************************
**      memory objects support                         **
**           -- new and improved                       **
**  see moclass.nfo for details                        **
**-----------------------------------------------------**
** Initial Release : pype - 28.11.3 : time for fresh   **
*********************************************************/
@plugin "symbols.pl"

#include <sys/global.h>
#include <mem/moclass.h>
#include <mem/momsg.h>
#include <mem/paging.h>
#include <mem/pgareas.h>
#include <sys/error.h>
#include <sys/naming.h>



kdsNamer *moSystemClasses=NULL;
kdsNamer *moSysLocalClasses=NULL;

#define DBMOMSG DBMEM|DBSYNC


//! initialise the memory classes framework
/*! looks like we don't have much things to do anymore. The KDS sets
 *  kds://system.moclass.* and kds://local.moclass.* now carry most
 *  of the stuff ... we'll just have to make sure they both exists.
 *  We could also make sure the local process point to the local set,
 *  but this should rather be done at "process init", shouldn't it.
 */

/**** modinit ****
	{"memory objects",INIT_STAGE3|INIT_USES,moInit},
******************/


/**** modinit_h ****/
kStatus moInit()
{
  moSystemClasses=kdsLookup(NULL,"system.moclass",NULL).set;
  return SUCCESS;
}

group "ksyms.mo" {
     
//! get the root copy of a memory class from it's symbolic id.
/*! unlike what happens with moFindClass, no cloning operation
 *  is performed.
 */
moClass* export("findSystemClass") moFindSystemClass(char *name)
{
  moClass* ref;

  enter(DBMEM|DBMISC,"moclass::system lookup");
  if (!name) return xleave(moClass*, NULL);
  sign("looking up %s in system.moclass.*...",name);
  anykey();
  ref=kdsLookup(moSystemClasses,name,NULL).ptr;
  sign("%x\n",ref);
  return xleave(moClass*,ref);
}



//! creates compact method mask for a class.
/*! this allows the class designer to simply express the supported
 *  methods as an array of MOXXX_* rather than having to order them,
 *  shift and OR them and create the appropriate packed arrays. 
 *  The packed arrays will be allocated in KMEM_KERNEL or KMEM_USER
 *  depending on the class's storage mode.
 */

kStatus export("Pack") moPackVtable(moClass *me)
{
  int i,j,max,nbits;
  struct moImplemented *imp=NULL;
  dword *packed=NULL;
  static char* pnames[]={"cmd","qry","err"};

  enter(DBMEM|DBINIT|DBMISC,"moclass::pack");
  for (i=0;i<3;i++) {
    imp=&(me->implements.all[i]);
    if (imp->max==MOCLASS_UNPACKED_MAGIC) {
      sign("packing up %s:%s ...\n",me->pname,pnames[i]);
      anykey();
      /* let's sweep the tags, looking for the maximum */
      for (j=0,max=0;imp->bits[j]!=0;j++) {
	sign("[%i]",imp->bits[j]);
	if (imp->bits[j]>max) max=imp->bits[j];
      }
      sign("higest value is %i\n",max);
      anykey();
      nbits=(max/32)+((max%32)?1:0);
      packed=kalloc(me->mode>MOCLASS_KREFERENCE?KMEM_USER:KMEM_KERNEL,nbits*sizeof(int));
      memset(packed,0,nbits*sizeof(int));
      sign("starting encoding at %x:\n",packed);
      for (j=0;imp->bits[j]!=0;j++) {
	setSetBits(packed,imp->bits[j],1,1);
      }
      sign("successfully encoded [%ax]\n",nbits,packed);
      anykey();
      imp->max=max+1;
      imp->bits=packed;
    }
  }
  return intleave(SUCCESS);
}


//! register a memory class.
/*! stores the class structure in the current process' classes tree.
 *  If the common class namer has been enabled and this class is
 *  located in microkernel common area, we also register the class
 *  structure in "system.moclass.*"
 *
 *  Note: we want to make sure that classes of a given kind are registered
 *  in compatible places. 
 */
kStatus export("RegisterClass") moRegisterClass(moClass *me)
{
  kStatus ok=FAIL;
  kdsNamer *where=NULL;
  moObject *owner=NULL;
  enter(DBMEM|DBMISC,"moclass::register");

  if (!moPackVtable(me)) return intleave(FAIL);

  switch(me->mode) {
  case MOCLASS_STATIC:
  case MOCLASS_SINGLETON:
  case MOCLASS_KREFERENCE:
  case MOCLASS_POOL:
    owner=pgaLookup(NULL,(vaddr_t)l2a(me))->owner;
    if (owner->_class->mode!=MOCLASS_SINGLETON)
      errlog(KLOG_ERROR,KERR_PARAM,
	     "moclass %s owned by %s cannot be registered withmode %i",
	     me->pname,owner->_class->pname,me->mode);
    where=moSystemClasses;
    break;
  case MOCLASS_EREFERENCE:
    owner=pgaLookup(NULL,(vaddr_t)l2a(me))->owner;
    if (owner->_class->mode==MOCLASS_ECLONED||owner->_class->mode==MOCLASS_LOCAL)
      errlog(KLOG_ERROR,KERR_PARAM,
	     "moclass %s owned by %s cannot be registered withmode %i",
	     me->pname,owner->_class->pname,me->mode);
    where=kdsLookup(NULL,"exec.moclass",NULL).ptr;
    break;
  case MOCLASS_KCLONED:
  case MOCLASS_ECLONED:
  case MOCLASS_LOCAL:
    where=kdsLookup(NULL,"local.moclass",NULL).ptr;
    if (!where) where=moSysLocalClasses;
    break;
    
  }

  if (!where) errsign(KERR_NOENT,"no KDS system classes defined");
  
  ok=kdsRegister(where, me->pname, KOBJ(me));

  log(KLOG_DEBUG,0,"registered in [%s] as [%s]: %i",
      (where && where->name)?where->name:"<unknown>",me->pname,ok);
  
  
  return intleave(ok);
}


//! locate the effective memory class that will handle a message.
/*! iterate on the class hierarchy until we find a class that 
 *  recognizes the message (according to the 'implements' array.
 *
 *  You can send a class-wide message using moClassSend.
 */
kStatus export("Send") moSend(moObject *obj, moMessage msg) 
{
  moClass *clss;
  int type=MOMSG_TYPE_I(msg)-1;
  int code=MOMSG_CODE(msg);
  kStatus ok=FAIL;
  enter(DBMOMSG,"mo::send");
  for (clss=obj->_class; clss ;clss=clss->super) {
    sign("%s@%x: ",clss->pname,clss);
    if (clss->implements.all[type].max==-1 ||
	(code < clss->implements.all[type].max && 
	 bitGet(clss->implements.all[type].bits, code))) {
      if (!clss->handler) log(KLOG_WARNING,0,"%s has no handler",clss->pname);
      else ok=clss->handler(clss, obj, msg);
      sign(ok?"ok\n":"fail\n");
      break;
    } else sign("delegates\n");
  }
  return intleave(ok);
}


//! locate the effective memory class that will handle a message.
/*! iterate on the class hierarchy until we find a class that 
 *  recognizes the message (according to the 'implements' array.
 *
 *  You can send a class-wide message using moClassSend.
 */
kStatus export("ClassSend") moClassSend(moClass *cls, moMessage msg) 
{
  moClass *clss;
  int type=MOMSG_TYPE_I(msg)-1;
  int code=MOMSG_CODE(msg);
  kStatus ok=FAIL;
  enter(DBMOMSG,"moclass::send");
  for (clss=cls; clss ;clss=clss->super) {
    sign("%s@%x: ",clss->pname,clss);
    if (clss->implements.all[type].max==-1 ||
	(code < clss->implements.all[type].max && 
	 bitGet(clss->implements.all[type].bits, code))) {
      ok=clss->handler(clss, NULL, msg);
      sign(ok?"ok\n":"fail\n");
      break;
    } else {
      sign("delegates");
      if (code >= clss->implements.all[type].max)
	sign("(oob %i >= %i)\n",code,clss->implements.all[type].max);
      else sign("!%i in [%ax]\n",code,(clss->implements.all[type].max/32)+1,
		clss->implements.all[type].bits);
    }
  }
  return intleave(ok);
}


//! the regular class descriptor cloning.
/*! This method uses the size reported in the moClass when cloning.
 *  It will check that this size is above sizeof(moClass) and return
 *  KERR_PARAM if it's not the case.
 *  Note that only *REFERENCE may be cloned this way.
 *
 *  The new instance will get MOCMD_CLONE message so that it can perform
 *  custom updates of local variables.
 */
#undef __FAIL_LEAVE(x)  //#
#define __FAIL_LEAVE(x) xleave(moClass*,x) //#
moClass* //#!type
export("CloneClass") moCloneClassDescriptor(moClass *mc)
{
  moClass *new_mc;
  enter(DBMEM|DBMISC,"moclass::clone");
  if (mc->mode!=MOCLASS_EREFERENCE &&
      mc->mode!=MOCLASS_KREFERENCE) 
    errlog(KLOG_ERROR,KERR_PARAM,"invalid request to clone %s: bad mode %i",
	   mc->pname,mc->mode);

  sign("cloning memory class descriptor %s@%x.\n",mc->pname,mc);
  if (new_mc=(moClass*)kalloc(KMEM_USER,mc->size)) {
    *new_mc=*mc;
    new_mc->mode=(mc->mode==MOCLASS_KREFERENCE)?MOCLASS_KCLONED:MOCLASS_ECLONED;
    sign("sending the CLONE command to %s@%x.\n",new_mc->pname,
	 new_mc);
    if (moClassSend(new_mc,MOCMD(CLONE,mc))) {
      sign("okay. registering the clone");
      moRegisterClass(new_mc);
    } else {
      sign("failed. freeing the clone\n");
      kfree(new_mc);
      new_mc=NULL;
    }
  }

  return xleave(moClass*,new_mc);
}


//! get a memory class from it's symbolic identifier
/*! The ID is first searched within the local classes set of the
 *  current address space. If this operation fails, the class is
 *  then CLONED from the set of root classes (system.moclass.*)
 *  and a CLONE of the root class is returned.
 */
moClass* export("FindClass") moFindClass(char *name)
{
  moClass *it=NULL;
  
  enter(DBMEM|DBMISC,"moclass::lookup");

  sign("looking for local.moclass.%s ... ",name);
  it=kdsLookup(kdsLookup(NULL,"local.moclass",NULL).set,name,NULL).ptr;
  sign("%x\n",it);
  if (!it) {
    it=kdsLookup(kdsLookup(NULL,"exec.moclass",NULL).set,name,NULL).ptr;
    sign("exec.moclass.%s... %x\n",name,it);
  }
  if (!it) {
    it=kdsLookup(moSystemClasses,name,NULL).ptr;
    sign("system.moclass.%s... %x\n",name,it);
  }

  if (!it) errsign(KERR_NOENT,"no class found for %s",name);
  
  if (it->mode==MOCLASS_KREFERENCE || it->mode==MOCLASS_EREFERENCE) {
    sign("got a reference ... cloning it\n");
    it=moCloneClassDescriptor(it);
  }
  return xleave(moClass*,it);
}


  /*! scans through the local pgAreas list for a memory object 
   *  of class classname.
   */
moObject* export("lookup") moLookup(char *classname) 
{
  avlCursor *objects=(avlCursor*) avlMap(pgCurrSpace()->areas->byAddr);
  struct pga_internal_ad *pa=NULL;
  for (pa=objects->_class->move(objects,SET_SEEKBOF);pa;
       pa=objects->_class->move(objects,SET_SEEKNEXT)) {
    moObject *owner=pa->k.uid->owner;

    if (!owner || !owner->_class || !owner->_class->pname) {
      log(KLOG_SEVERE,0,"area [%x .. %x] has wrong class %x %s",
	  pa->k.base, pa->k.limit, owner?owner->_class:owner,
	  owner?(owner->_class?owner->_class->pname:"<no class>"):"<no owner>");
      continue;
    }
    if (strcmp(owner->_class->pname,classname)==0)
      break;
  }
  objects->_class->kill(objects);
  return pa?pa->k.uid->owner:NULL;
}

}
