/* -- slang -- */ 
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

#include <sys/global.h>
#include <file/sfs.h>
#include <sys/sos.h>
#include <sys/svcstruc.h>
#include <slang.h>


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

#ifdef __SFS_LIST_READY__
/*
struct sfsdir_object {
  set_inherit(sfsdir);
  void *mapped;
} directory = {
  class:NULL,
  itemsize: sizeof(SFSdirentry),
  keysize: 8,
  compare:NULL,
  curstors:NULL,
};

typedef struct setcursor_class sfsdircursor_class;
struct setcursor_class sfsDirCursorClass={
  ctor: sfsCursorCtor,
  dtor: sfsCursorDtor,
  copy: NULL;
  move: sfsCursorMove,
}

struct sfsdircursor_object {
  setcursor_inherit(sfsdir);
}
*/
#endif

server("sfs-boot-dir","sys.files")
     implements("map")
     
     method("open") 
     //! create a file image from a given filename.
     
_sfsOpen(void *s, struct kfileMsg *m) 
{
  void *mapped=NULL;
  char shortname[8]={0,0,0,0,0,0,0,0};
  int i,fullsize;
  enter(DBFILE,"sfs(/boot)::open");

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
  } else return intleave(KERR_NOENT);
  
  return intleave(KDSE_OK);
}
method("close") 
_sfsClose(void *s, struct sfsFileImage *fi) 
{
  enter(DBFILE,"sfs(/boot)::close");
  kfree(fi);
  return intleave(KDSE_OK);
}

method("map") 
_sfsMap(void *s, struct kfileMsg *m) 
{
  void *mapped=NULL;
  char shortname[8]={0,0,0,0,0,0,0,0};
  int i,fullsize;
  enter(DBFILE,"sfs(/boot)::map");

  sign("preparing filename %s\n",m->name);
  
  for (i=0;m->name[i] && i<8;i++) shortname[i]=m->name[i];

  sign("mapping file [%ac] ...",8,shortname);
  mapped=SOS_map(shortname,&fullsize);
  sign("%x\n",mapped);
  if (mapped) {
    m->mapped=mapped;
    m->size=fullsize;
  } else return intleave(KERR_NOENT);
  return intleave(KDSE_OK);
}

method("list") 
     /*! return a "cursor" object to browse the directory. */
_sfsList(void *s, struct kfileMsg *m) 
{
  return intleave(KDSE_NOIMP);
}
end

_open_ sfs_server_start() {
  struct kfileMsg m={name:"."};
  _sfsMap(NULL,&m);
#ifdef __SFS_LIST_READY__
  directory.mapped=m.mapped;
#endif
}

end

