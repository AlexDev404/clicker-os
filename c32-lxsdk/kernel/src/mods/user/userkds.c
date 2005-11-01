/******************************************************************
 ** Provide access to KDS from userlevel
 **--------------------------------------------------------------**
 ** Initial release: pype, not released yet.                     **
 *****************************************************************/
@plugin "resource.pl","list.pl","client.pl","error.pl"

using "sys.binterpreter":program as prog;

#include <sys/kds.h>
#include <mem/import.moh>
#include <koLib/setavl.h>
#include <mem/pgareas.h>

//#define __PARANOIA__


#ifdef __PARANOIA__
#include <sys/display.h>
#include <sys/interrpt.h>
#endif


kStatus _ensureImporter() {
  moClass *cl;
  if (!getImporter()) {
    if ((cl=moFindClass("import"))) {
      moImportInit params={size:512};
      moImportObject *importer=(moImportObject*)cl->create(cl,&params);
      
      return importer!=NULL;
    } else return FAIL;
  } else return SUCCESS;
}


@resource kdsStub as "KSRV" {

  private {
    kdsClient *myclient;
    kdsService *svc;
  };

  //! prepare the resource slot for the system.
  create(@user(char*) svcpath, unsigned preferences) {
    kdsNamer *services = kdsLookup(NULL,"services",NULL).set;
    
    char *itfname=svcpath;

    DbPid=kCurrentTask();
    enter(DBINIT|DBSCALL,"ksrv::ksrv");
    sign("svcpath=%s, preferences=%x\n", svcpath, preferences);
    anykey();

    if (!_ensureImporter()) errlog(KLOG_ERROR,0,"cannot create importer");
    while (itfname-svcpath<svcpath.length && *itfname!=':')
      itfname++;
    if (itfname-svcpath<svcpath.length) itfname++;
    svc=kdsLookup(services,svcpath,NULL).ptr;
    
    sign("resolved to service %x, interface '%s'\n",svc,itfname);
    anykey();

    DbMsk|=DBKDS;
    myclient=kdsAddClient(svc,itfname,NULL,NULL);
    if (!myclient) fatal("couldn't get a client for user request");
    sign("setting preferences for client %x on itf %x to %i...\n",
	 myclient, myclient?(dword)myclient->itf:-1, preferences);
    anykey();
    myclient->preferences=(void*)preferences;
    sign("refreshing client (policy = %x, select= %x)\n",
	 myclient->itf?(dword)myclient->itf->svc->policy:-1, 
	 (myclient->itf&&myclient->itf->svc->policy)
	 ?(dword)myclient->itf->svc->policy->select:-1);

    anykey();
    kdsClientRefresh(myclient);
    sign("client %x ready ^_^\n",myclient);

    /* hack: we don't know the number of methods at compile-time so we create a new
     *   class at ctor-time which will have all methods pointing towards the stub ;)
     */
    {
      kresClass* newclass=kalloc(KMEM_USER,sizeof(kresClass)+
				 (myclient->itf->nbmethods+1)*sizeof(void*));
      int i;
      sign("preparing new class in %x with %i methods\n",
	   newclass, myclient->itf->nbmethods);
      anykey();
      *newclass=(kresClass) {
	id:        svcpath,
	nbMethods: myclient->itf->nbmethods+1,
	new:       NULL,
	kill:      __resource->_class->kill,
      };
      newclass->method[0]=NULL;
      for (i=1;i<=myclient->itf->nbmethods;i++) {
	newclass->method[i]=__resource->_class->method[0];
	sign("[%x]",newclass->method[i]);
      }
      /** explicitly altering CM variable due to the nature of kdsstub */
      __resource->_class=newclass;
      
    }
    sign("all done ^-^\n");
    leave();
  }

  destroy() {
    kfree(__resource->_class);
    kdsUnregisterClient(myclient);
  }

  method wrapper(@user(void*) msg) {
    return kdsInvoque(myclient, __params->mid, msg);
  }
}


@resource kdsName as "KNAM" {
  private {
    //! store the namer where we are
    kdsNamer *namer;
    //! the memory object used for local imports mapping
    moImportObject *import;
    //! the iterator (if we have to iterate ;)
    xsetcursor_object *iterate;
    //! the last namer we found (for enter() call)
    kdsNamer *child;
    //! the mappings local to this namer
    @list(struct local_import*) mappings; 
  };
  
  //! prepare the resource slot for the naming.
  /*! params 1 and 2 define the user-string containing the requested path.
   */
  create(@user(char*) upath) 
  {
    byte type;
    enter(DBINIT|DBSCALL,"knam::knam");
    namer=kdsLookup(NULL,upath,&type).set;
    if (!_ensureImporter()) errlog(KLOG_ERROR,0,"cannot create importer");

    sign("user base path %s resolved as %x",upath,namer);
    anykey();
    /** todo: check if we actually got a namer :P */

    import=(moImportObject*) moLookup("import");
    if(!import) {
      moImportInit params={
	size: 128,
	pool: getSysGlocals()->thread->pnfo->userSpace,
      };
      moClass *_class=moFindClass("import");
      import=(moImportObject*)_class->create(_class,&params);
    }
    sign("target namer is %x -- memory class for imports at %x",namer,import);
    anykey();
    leave();
  }
  
  destroy() {
    // release all mappings.
  }

  //! tells how many entries exists in the set.
  method count()  {
    return namer->store->items;
  }

  method lookup(@user(char*) key, @out unsigned target, 
		@out unsigned len) {
	  
     byte type;
     kdsValue val;
     // set up the local KDS domain.
     enter(DBSCALL,"knam::lookup");
     val=kdsLookup(namer,"current",&type);
     sign("KNAM test returned %x(%i)\n",val.i,type);
     val=kdsLookup(namer,key,&type);
     sign("KNAM looking up for %s returned %x(%i)",key,val.i, type);
     
     anykey();
     switch(type) 
       {
	case KDS_ATOMIC|KDSA_INT:
	case KDS_SERIAL:
	case KDS_ATOMIC|KDSA_POINTER:
	  target=val.i;
	  len=0;
	  break;
	case KDS_ATOMIC|KDSA_ALPHA:
	  // we assume we received a mapping of the remote string
	  // the user should have provided a 2-slots 
	  len=strlen(val.str);
	  target=val.i;
	  break;
	case KDS_ATOMIC|KDSA_RAW:
	  // same assumption about mapping
	  len=*(((dword*)val.ptr)-1);
	  target=val.i;
	case KDS_SET:
	  // now, if the user wishes, we can enter the set later.
	  child=val.set;
	  target=0;
	  len=0;
	  break;
	case KDS_OBJECT:
	  // we should store the recognizer or something alike :P
	  target=0;
	  len=0;
	  break;

	default:
	  target=0;
	  len=0;
	  break;
	  
       }
     leave();
     return type;
  }

}


