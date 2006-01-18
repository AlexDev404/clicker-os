/******************************************************************
 ** Small File System server                                     **
 **--------------------------------------------------------------**
 ** creates file images from SOS map() "system" call             **
 ** We should define a policy for this service such that if a    **
 ** file cannot be found on one server, it's checked on the other**
 ** until no more servers exist.                                 **
 **--------------------------------------------------------------**
 ** Note : the services.sys.file is restricted area : it's only  **
 **  for kernel use and should not be accessible to user level . **
 **  a more complete file service will be needed, anyway...      **
 **--------------------------------------------------------------**
 ** Intial release : pype 11.2.2 - first brick for the FileSystem**
 ******************************************************************/
@plugin "client.pl"
using "sys.files":map as sfs;

#include <sys/global.h>
#include <sys/sos.h>
#include <sys/kalloc.h>

/** for enforcing SFS mapping */
#include <mem/moclass.h>
#include <mem/pgareas.h>
#include <mem/paging.h>


/* used for the "write" call : our files are read only! */
int _fifail()
{
   return -1;
}

int _fisuccess()
{
  return 0;
}

/* how do we read the memory-mapped file ?? */
int _firead(sfsFileImage *img, sfs_offset start, ulong size, void *to)
{
   enter(DBFILE,"fakeFile::read");
   sign("read [%x .. %x[ from pseudo-file %x (size=%x)\n",
	start,start+size, img, img->filesize);
   if (start+size > img->filesize) return intleave(-1);
   sign("memcpy ...");
   memcpy(to,img->buffer+start,size);
   sign("copied: [%ac]\n",size,to);
   anykey();

   sign("done\n");
   return intleave(size);
}


//! the file class for boot file system.
/*! this class defines how we can perform basic operations on files 
 *  from the /BOOT filesystem like reading/writing to an opened file.
 */
sfsImageClass sfsBootDirClass={
  _firead,_fifail,_fisuccess
};

moClass moclassSfsDisk={
  pname:"SFSramdisk",
  mode: MOCLASS_SINGLETON,
  super: &moRootClass,
};

extern void *diskimage_base, *diskimage_end;

static kStatus _enforceSFSmapping() {
  static moObject moSfsDiskImage={_class:&moclassSfsDisk};
  pgAreaInfo* pinfo=pgaLookup(NULL,l2a(diskimage_base));
  pgfList* lst=NULL;

  enter(DBMISC|DBFILE,"SFS::mapramdisk");

  /** backward compatilibilty: assume image is in microkernel if no pointers
   *  are given */
  if (!diskimage_base && !diskimage_end) return intleave(SUCCESS);

  kaStep("checking SFS ramdisk in process %x",getSysGlocals()->thread->pnfo);

  if (pinfo && pinfo->owner) {
    kaStep("area [%x..%x[ owned by %s@%x",
	   pgaBase(pinfo),pgaLimit(pinfo), pinfo->owner->_class->pname, pinfo->owner);
  }


  /** system process has it already mapped, so trying to re-map it
   *  will just lead to havoc (incompatible attributes)
   */
  if (getSysGlocals()->thread->pnfo==&sysProcess) return intleave(SUCCESS);


  /** we previously mapped the area already. likely to be during previous 
   *  client initialization in the same process.
   */
  if (pinfo->owner == &moSfsDiskImage) return intleave(SUCCESS);

  if (pinfo->owner == &moInvalidObject) {
    kStatus ok;
    pgLockMap();
    pinfo=pgaSetup(NULL,l2a(diskimage_base), l2a(diskimage_end),&moSfsDiskImage);
    sign("set up [%x..%x[ as SFSramdisk: area@%x\n",
	 l2a(diskimage_base), l2a(diskimage_end), pinfo);
    lst=pgListPush(NULL,l2mm(diskimage_base),
		   mm_Size2Pages(diskimage_end-diskimage_base));
    sign("page list created at %x\n",lst);

    sign("enforcing mapping (as readonly)\n");
    if (pinfo && lst)
	ok=pgSetMap(l2a(diskimage_base), l2a(diskimage_end), lst, PGMAP_READONLY);
      pgListDrop(lst);
      pgUnlockMap();
      return intleave(ok);
  } else {
    errlog(KLOG_DEBUG,0,"area [%x..%x[ already owned by %s@%x",
	   pgaBase(pinfo),pgaLimit(pinfo), pinfo->owner->_class->pname, pinfo->owner);
  }
}

#define NEED_MAP_CHECK (void*)SFS_MAGIC('?','?','?','?')
#define RAMDISK_MAPPED (void*)SFS_MAGIC('D','I','S','K')
#define CANNOT_MAPDISK (void*)SFS_MAGIC('f','a','i','l')


server "sys.files" {
  implements map {
    //! create a file image from a given filename.
     
    method open(koList *state, message m) {
      void *mapped=NULL;
      char shortname[8]={0,0,0,0,0,0,0,0};
      int i,fullsize;
      enter(DBFILE,"sfs(/boot)::open");

      if (state) {
	if ((void*)state->next!=getSysGlocals()->thread->pnfo) {
	  state->data=NEED_MAP_CHECK;
	  state->next=(void*)getSysGlocals()->thread->pnfo;
	}
	if (state->data==NEED_MAP_CHECK)
	  state->data=_enforceSFSmapping()?RAMDISK_MAPPED:CANNOT_MAPDISK;
	if (state->data==CANNOT_MAPDISK)
	  errkancel(KERR_INTERNAL,"unable to access SFS from this process");
	if (state->data!=RAMDISK_MAPPED)
	  errkancel(KERR_PARAM,"unknown state %ac from %x",4,state->data, state);
      } else {
	kaStep("no state given to SFS::open. Assuming core process");
      }
	
      sign("preparing filename %s\n",m->name);
      
      for (i=0;m->name[i] && i<8;i++) shortname[i]=m->name[i];
      
      sign("mapping file ...");
      mapped=SOS_map(shortname,&fullsize);
      sign("%x\n",mapped);
      if (mapped) {
	sfsFileImage* img=kalloc(KMEM_USER,sizeof(sfsFileImage));
	sign("initializing file image structure");
	*img=(sfsFileImage){
	  _class:&sfsBootDirClass,
	  filesize:fullsize,
	  buffer:mapped,
	};
	m->mapped=img;
      } else
	errlog(KLOG_WARNING,KERR_NOENT,"failed to locate boot file %s",shortname);
      return intleave(KDSE_OK);
    }

    method close(void *s, message m) {
      enter(DBFILE,"sfs(/boot)::close");
      kfree(m->fi);
      return intleave(KDSE_OK);
    }

    method map(void *s, message m) {
      void *mapped=NULL;
      char shortname[8]={0,0,0,0,0,0,0,0};
      int i,fullsize;
      enter(DBFILE,"sfs(/boot)::map");
      
      sign("preparing filename %s\n",m->name);
      
      for (i=0;m->name[i] && i<8;i++) shortname[i]=m->name[i];
      
      sign("mapping file [%ac] using %x ...",8,shortname, Sapi.map);
      mapped=SOS_map(shortname,&fullsize);
      sign("%x\n",mapped);
      if (mapped) {
	m->mapped=mapped;
	if (m->size) *m->size=fullsize;
      } else return intleave(KERR_NOENT);
      return intleave(KDSE_OK);
    }


     /*! return a "cursor" object to browse the directory. */
    method list(void *s, message m) {
      return intleave(KDSE_NOIMP);
    }
  }

  on wakeup(kdsImplement *imp, kdsClient *c, enum kdsStatusOperation op) {
    switch(op) {
    case KDSSOP_INITIALIZE:
      imp->setstate=imp->srvr->wakeup;
      log(KLOG_LOG,0,"sfs::boot initialized with implementation@%x");
      break;
    
    case KDSSOP_CREATE:
      c->selected=lCons(NEED_MAP_CHECK, getSysGlocals()->thread->pnfo);
      break;
    case KDSSOP_DELETE:
      lDiscard(c->selected);
      c->selected=NULL;
    }
  }
}

