/******************************************************************
 ** Provide access to KDS from userlevel
 ** the 
 **--------------------------------------------------------------**
 ** Initial release: pype, not released yet.                     **
 *****************************************************************/
@plugin "resource.pl","list.pl"

#include <sys/kds.h>
#include <mem/import.moh>
#include <koLib/setavl.h>
#include <mem/pgareas.h>



  /*! scans through the local pgAreas list for a memory object 
   *  of class classname.
   */
moObject* moLookup(char *classname) 
{
  avlCursor *objects=(avlCursor*) avlMap(pgCurrSpace()->areas->byAddr);
  pgAreaInfo *pa=NULL;
  for (pa=objects->_class->move(objects,SET_SEEKBOF);pa;
       pa=objects->_class->move(objects,SET_SEEKNEXT)) {
    if (strcmp(pa->owner->_class->pname,classname)==0)
      break;
  }
  objects->_class->kill(objects);
  return pa?pa->owner:NULL;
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
    namer=kdsLookup(NULL,upath,&type).set;
    import=(moImportObject*) moLookup("import");
    if(!import) {
      moImportInit params={
	pool: getSysGlocals()->thread->pnfo->userSpace,
      };
      moClass *_class=moFindClass("import");
      import=(moImportObject*)_class->create(_class,&params);
    }
    //    assert(import);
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
     // set up the local KDS domain.
     kdsValue val=kdsLookup(namer,key,&type);
     switch(type) 
       {
	case KDS_ATOMIC|KDSA_INT:
	case KDS_SERIAL:
	case KDS_ATOMIC|KDSA_POINTER:
	  target=val.i;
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
	  break;
	case KDS_OBJECT:
	  // we should store the recognizer or something alike :P
	  break;
	default:break;
	  
       }
     return type;
  }

}


