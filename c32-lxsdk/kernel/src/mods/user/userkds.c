/******************************************************************
 ** Provide access to KDS from userlevel
 ** the 
 **--------------------------------------------------------------**
 ** Initial release: pype, not released yet.                     **
 *****************************************************************/
@plugin "resource.pl","list.pl"
#include <syscall.h>
#include <sys/resource.h>

/* all the available operations */
typedef enum kdscodes {
  KDS_METHODS,
};


@resource kdsName as 'KNAM' {
  private {
   //! store the namer where we are
   kdsNamer *namer;
   //! the memory object used for local imports mapping
   moImportObject *import;
   //! the iterator (if we have to iterate ;)
   xset_cursor_object *iterate;
   //! the last namer we found (for enter() call)
   kdsNamer *child;
   //! the mappings local to this namer
   @list(struct local_import*) mappings; 
  }
  
  //! prepare the resource slot for the naming.
  /*! params 1 and 2 define the user-string containing the requested path.
   */
  create(@user(char*) upath) {
    byte type;
    namer=kdsLookup(NULL,upath,&type);
    assert(type==KDS_SET;
    import=moLookup("import");
    if(!import) {
       moImportInit params=
	 {
	    pool: getSysGlocals()->thread->pnfo->user;
	 };
       moClass *_class=moFindClass("import");
       import=_class->create(_class,&params);
    }
    assert(import);
  }
  
  destroy() {
  }

  //! tells how many entries exists in the set.
  method unsigned count()  {
     return namer->store->items;
  }

  method kdsBindingFlag lookup(@user(char*) key, @out(kdsValue) target, 
			       @out(unsigned)len) {
	  
     byte type;
     // set up the local KDS domain.
     kdsValue val=kdsLookup(namer,key,&type);
     switch(type) 
       {
	case KDS_ATOMIC|KDSA_INT:
	case KDS_SERIAL:
	case KDS_ATOMIC|KDSA_POINTER:
	  target=val;
	  break;
	case KDS_ATOMIC|KDSA_ALPHA:
	  // we assume we received a mapping of the remote string
	  // the user should have provided a 2-slots 
	  len=strlen(val.str);
	  target.str=val.str;
	  break;
	case KDS_ATOMIC|KDSA_RAW:
	  // same assumption about mapping
	  len=*(((dword*)val.ptr)-1);
	  target=val;
	case KDS_SET:
	  // now, if the user wishes, we can enter the set later.
	  child=val.set;
	  break;
	case KDS_OBJECT:
	  // we should store the recognizer or something alike :P
	  break;
	default:break;
	  
       }
     return type;

  }

}


