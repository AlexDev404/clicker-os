/****************************************************************
 ** Structure of Small File System header                      **
 **------------------------------------------------------------**
 ** Initial release : 22.9.1 - pype - extracts from kmod.h     **
 ****************************************************************/

#ifndef __FILE_SFS_H
#define __FILE_SFS_H

//! encodes a magic field to sfs-magic type. Byte-order dependent.
#define SFS_MAGIC(str) (str[0]+str[1]*256+str[2]*65536+str[3]*256*65536)

//#define SFS_KERNEL_MAGIC 0x6e72654b        // "Kern"
//#define SFS_MODULE_MAGIC 0x646f6d4b        // "Kmod"
//#define SFS_DSKIMG_MAGIC 0x6b736944        // "Disk"
#define SFS_KERNEL_MAGIC SFS_MAGIC("Kern")
#define SFS_MODULE_MAGIC SFS_MAGIC("Kmod")
#define SFS_DSKIMG_MAGIC SFS_MAGIC("Disk")

//! an offset in an SFS file
typedef ulong sfs_offset;
//! a magic identifier
typedef ulong sfs_magic;
//! a target address in memory 
typedef ulong sfs_ptr;


//! Small FileSystem Header
typedef struct sfsHeader {
  sfs_magic magic;           //!< Clicker File Magic Signature
  ulong lsize;           //!< total amount of bytes to read
  ulong alloc;           //!< total amount of bytes to allocate
  sfs_offset entry;           //!< logical entry-point
} sfsHeader;

typedef struct sfsFileImage{
  struct sfsImageClass* _class;
  int filesize;
  void *buffer; //!< class dependent structure pointer
} sfsFileImage;

//! representation of a file 
typedef struct sfsImageClass {
  int (*read)(sfsFileImage * img, sfs_offset start, ulong size, void *to);
  int (*write)(sfsFileImage * img, sfs_offset start, ulong size, void *from);
  int (*close)(sfsFileImage *img);
} sfsImageClass;

#define sread(i,st,sz,to) ((i && i->_class && i->_class->read)?(i->_class->read(i,st,sz,to)):-1)
#define swrite(i,st,sz,from) ((i && i->_class && i->_class->write)?i->_class->write(i,st,sz,from):-1)
#define sclose(i) ((i && i->class && i->_class->close)?i->_class->close(i):-1)


#define SFSHSZ sizeof(sfsHeader)

//! message sent to the SFS server
/*
typedef struct sfsMessage {
  char *filename; // which file is required ?
  void *retval;   // the return value (usually a sfsImage)
  int size; // optionnal file size (for map call).
} kfileMsg;
*/
typedef struct kfileMsg {
  char *name;
  void *mapped;
  int size;
} kfileMsg;


#endif
