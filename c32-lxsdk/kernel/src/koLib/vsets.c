/*******************************************************************
 ** Abstract sets support                                         **
 **---------------------------------------------------------------**
 *******************************************************************/

//#define __NO_DEBUG__
#define __VIRTUAL_SETS__
#include <sys/global.h>
#include <koLib/sets.h>
#include <sys/kalloc.h>
#include <koLib/cursor.h>
#include <sys/error.h>

#include <sys/naming.h>

// some macros for easy alloc/free.
#define new() kalloc(KMEM_KDS,sizeof(vset_object))
#define delete(x) kfree(x);

//! Insert a new class into virtual class set
void vset_addClass(vset_class **vclass, vset_class *it)
{
  vset_class *c,*p;
  enter(DBSTORE,"vset::addClass");
  sign("seek");
  for (c=*vclass,p=NULL; c && c-> maxitems > it->maxitems; p=c,c=c->next)
    sign(".");
  sign("inserting");
  it->next=c;
  if (p) p->next=it; else *vclass=it;
  sign("done\n");
  leave();
}

//----------------------------------------------------------------------
//! builds a virtual set
/*! We browse the list defining the virtual class looking for the first
 *  set type that can hold at least MINSIZE items
 *  Once this "effective class" is found, we just instanciate it :)
 *///-------------------------------------------------------------------
vset_object *vsetCtor(vset_class *vclass,dword minsize,
		      int (*nextsize)(int currsize),
		      int isize, int ksize, int (*cmp)(void *k1, void* k2))
{
#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) xleave(vset_object*,x)
  vset_object *me=NULL;
  enter(DBSTORE,"vset::vset");
  sign("looking up for a vclass from %x holding %i items:\n",vclass,minsize);
  while(vclass && vclass->maxitems<minsize) {
    sign("(%x:only %i items)",vclass,vclass->maxitems);
    vclass=vclass->next;
  }
  if (vclass) {
    sign("* building vset_object\n");
    me=new();
    me->vclass=vclass;
    me->active=vclass->_class;
    me->items=0;
    sign("* building effective object\n");
    me->set=vclass->_class->xctor(isize,ksize,cmp,vclass->initparams);
    me->nextsize=nextsize;
  }
  else 
    errlog(KLOG_ERROR,KERR_NOENT,
	   "VSETS - no effective class for the requested size\n");
  return xleave(vset_object*,me);
}
#undef __FAIL_LEAVE
#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)

//-----------------------------------------------------------------
//! initialize a existing VSET object
/*! \param me: pointer to the initialised object
 *  \param vclass: virtual class to be instanciated
 *  \param minsize: minimal amount of record
 *  \param nextsize: computes the new size if overflow
 *  \param isize: bytesize of a record
 *  \param ksize: bytesize of a key
 *  \param cmp:   comparison function
 *///--------------------------------------------------------------
void vsetInit(vset_object *me, vset_class *vclass,dword minsize, 
	      int (*nextsize)(int currsize),
	      int isize, int ksize, int (*cmp)(void *k1, void* k2))
{
  enter(DBSTORE,"vset::vset");
  sign("looking up for a vclass from %x holding %i items:\n",vclass,minsize);
  while(vclass && vclass->maxitems<minsize) {
    sign("(%x:only %i items)",vclass,vclass->maxitems);
    vclass=vclass->next;
  }
  if (vclass) {
    sign("* building vset_object\n");
    me->vclass=vclass;
    me->active=vclass->_class;
    me->items=0;
    sign("* building effective object\n");
    me->set=vclass->_class->xctor(isize,ksize,cmp,vclass->initparams);
    me->nextsize=nextsize;
  }
  else 
    log(KLOG_ERROR,KERR_NOENT,
	"VSETS - no effective class for the requested size\n");
 leave();
}
  
//-----------------------------------------------------------
//! Destroys a virtual set
/*! We just destroy the effective set, then the "vset" object
 *///--------------------------------------------------------
void vsetDtor(vset_object *me)
{
  me->active->dtor(me->set);
  delete(me);
}

//-----------------------------------------------------------
//! converts a set to a bigger-sized one
/*! note: we never go down in the class list: always up!
 *  The technique used for conversion is to sequentially  
 *  sweep the current set and to insert items in the new.
 *  We then delete the old set.
 *///--------------------------------------------------------
void vsetConvert(vset_object *me)
{
  int newsize;
 
  vset_class *c;
  
  enter(DBSTORE,"vset::convert");
  newsize=me->nextsize(me->items);
  sign("looking up for effective class (new size=%i)",newsize);
  for(c=me->vclass; c && c->maxitems < newsize ; c=c->next)
    sign(".");
  if (c) {
    xset_object *newset;
    xset_object *oset=me->set;
    setcursor_object *cur;

    sign("found %x\n",c);
    sign("* creating the new set...");
    newset=c->_class->xctor(oset->itemsize,oset->keysize,
			   oset->compare,c->initparams);
    if (newset) sign("ok (%x)\n",newset); else error("building newset");
    sign("* getting a cursor for old set...");
    cur=c->_class->map(oset);
    if (cur){
      setcursor_class *cclass=cur->_class;
      set_addMethod *adder=newset->_class->add;
      sign("ok (%x)\n",cur);
      sign("* copying records");
      for (cclass->move(cur,SET_SEEKBOF);cur->stat!=SETCS_ATEOF;
	   cclass->move(cur,SET_SEEKNEXT)) {
	adder(newset,cur->curr,cur->curr);
	sign(".");
      }
      sign("done\n");
      cclass->dtor(cur);
      sign("* killing old set...\n");
      oset->_class->dtor(oset);
      sign("* updating vset...\n");
      me->active=c->_class;
      me->vclass=c;
      me->set=newset;
    } // end of "if (cur)"
    else log(KLOG_ERROR,0,"vset convert - cursor building");
  } //end of "if (c)"
  else {
    sign("failed\n");
    log(KLOG_ERROR,0,"vset conversion");
  }
  leave();
}


#define offset(__type,field) KDS_ATOMIC|__type|KDS_CONSTANT,(kdsValue){i:(((void*)&(sample.field)) - ((void*)&(sample)))}

/**** modinit_h ****/
kStatus vsetsKdsSetup()
{
  set_class sample;
  kdsNamer* class;
  class=(kdsNamer*)kdsRegister(NULL,"koLib.set.class",
		    KDS_SET,(kdsValue){i:0});

  kprint("preparing koLib.set.class");
  anykey();
  kdsRegister(class,"ID",offset(KDSA_INT,id));
  kdsRegister(class,"CTOR",offset(KDSA_POINTER,ctor));
  kdsRegister(class,"DTOR",offset(KDSA_POINTER,dtor));
  kdsRegister(class,"flags",offset(KDSA_INT,flag));
  kdsRegister(class,"add",offset(KDSA_POINTER,add));
  kdsRegister(class,"del",offset(KDSA_POINTER,del));
  kdsRegister(class,"find",offset(KDSA_POINTER,find));
  kdsRegister(class,"map",offset(KDSA_POINTER,map));

  return kdsSetClass("koLib.set.class","koLib.set",NULL,NULL);
}


extern set_class setAvlClass,setBtreeClass;

/**** modinit_h ****/
kStatus vsetsKdsCheck()
{
  kprint("registering known koLib.set classes... ");
  anykey();
  kdsRegister(NULL,"koLib.set._btree_",
		KDS_OBJECT|KDS_SERIAL_REQUEST,
		(kdsValue){ptr:&setBtreeClass});
  anykey();
  kdsRegister(NULL,"koLib.set._avl_",
		     KDS_OBJECT|KDS_SERIAL_REQUEST,
		     (kdsValue){ptr:&setAvlClass});
  kprint("testing reverse lookup");
  anykey();
  if (kdsRLookup(NULL,"koLib.*",setAvlClass.id,NULL)!=
	(char*)&setAvlClass) errlog(KLOG_SEVERE,0,"reverse lookup test failed\n");
  if (kdsRLookup(NULL,"koLib.*",setBtreeClass.id,NULL)!=
	(char*)&setBtreeClass) errlog(KLOG_SEVERE,0,"reverse lookup test failed\n");
  return SUCCESS;
}


/**** modinit ****
	{"kolib.set.class",INIT_STAGE3|INIT_USES,vsetsKdsSetup,vsetsKdsCheck},
******************/
