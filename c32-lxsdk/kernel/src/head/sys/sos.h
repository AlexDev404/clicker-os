/******************************************************************/
/*! \file
 ** \brief Interfacing with SOS subsystem.                       **
 ** \see http://clicker.sourceforge.net/docs/cake/system-startup.html#SOS */
/**--------------------------------------------------------------**
 ** Initial Release 25/8/00 (Pype)                               **
 ** Last Debug      -nope-                                       **
 ** Last Change     30.09.00 Pype - SOS_show does returns        **
 **   20.01.04: SOS_crash doesn't return to SOS until #define'd  **
 ******************************************************************/

#ifndef __SOS_H
#define __SOS_H
//! version number of SOS 'pseudo-standard'
#define SOS_VERSION_MINOR 2
#define SOS_VERSION_MAJOR 0

//! API exported by the Small Operating System stub 
/*! All those methods are void f() because arguments are passed through
 *  cpu registers :-/ 
 *  You should _not_ use those pointers, but rather their C wrappers
 *  \sa SOS_exit, SOS_crash, SOS_ver, SOS_map, SOS_show, SOS_print
 */
struct SOSapi {
  void (*exit)();   //!< nicely return to host system (DOS, BIOS, whatever)
  void (*crash)();  //!< returns to host system signalling a crash
  void (*ver)();    //!< ask the current version of the system
  struct kInitHeader *env; //!< environment structure
  void (*map)();    //!< loads a boot file into memory (and returns its address)
  void (*show)();   //!< move to another system console
  void (*print)();  //!< displays a string on a console
  void *future;     //!< reserved for future enhancement
};

//! memory map as known by Small Operating System.
/*! Unless you're developing at the core level, you should not use these
 *  registers. Consider using memory properties instead.
 *  This structure is architecture specific!
 */
struct SOSptr {
  void *sosbase;    //!< base address for SOS internal datas
  void *medmembase; //!< base address for available memory between 1M and 8M
  void *kernelbase; //!< base address for Unique System Segment (USS)
  /*!< both SOS and kernel code are assuming they run in this segment. */
  void *lomembase;  //!< logical address for free 'system' memory (below 1M)
  /*!< logical address means offset within USS :) */
  void *lomemtop;   //!< logical end of free 'system' memory
  void *himembase;  //!< logical address for free 'high' memory (above 1M)
  void *himemtop;   //!< logical end of high memory
  void *maxhimem;   //!< max available physical address.
};

//! used for mmRegions preparation. 
enum MMSOS {
  MMSOS_SOSBASE,
  MMSOS_MEDMEMBASE,
  MMSOS_KERNELBASE,
  MMSOS_LOMEMBASE,
  MMSOS_LOMEMTOP,
  MMSOS_HIMEMBASE,
  MMSOS_HIMEMTOP,
};

//! system parameters
typedef enum kFlags {
  KFLG_PAGING=0x2,    //<! we must activate PAGED memory if available.
  KFLG_ZKERNEL=0x100, //<! we should un'zip' kernel and disk images.
  /*!< only SOS should be concerned by this flag: when kernel is running,
   *   it's already unzipped :)
   */
  KFLG_DISKIMG=0x200, //<! a disk image file should be loaded.
  /*!< that disk image will hold the "boot" file system. */
  KFLG_OLDCRT=0x10  , //<! this system has a S3 f**in video controller.
  /*!< this is used by SOS to know how to synchronise the Cathod Ray Tube
   *   controller when it uses overlay color for core debugging
   */
} kFlags;

//! kernel environment structure.
/*! This is the structure of the kernel.cfg file, which is loaded by SOS
 *  at boot time and can be accessed through Sapi.env
 *  \see http://clicker.sourceforge.net/docs/kernell-cfg.html
 */
typedef struct kInitHeader {
  dword magic;      //!< magic identifier 'Ccfg'
  version config;   //!< config file version
  version kernel;   //!< requested SOS version
  dword flags;      //!< kernel & SOS flags 
  /*!< (see kFlags structure) */
  word gdtsize;     //!< minimal number of entries in the GDT
  /*!< this will define how much thread and process can be started by the 
   *   system: each thread use one entry, each process (even without thread
   *   will also need one (for its Local Descriptor Table)
   */
  word idtsize;     //!< minimal number of entries in the IDT
  dword sysmem;      //!< amount of required 'low' memory (below 1 M)
  dword usermem;     //!< amount of required 'high' memory (above 1M)
  version memmap;   //!< lowest version of memory map (assumes ascending comp.)
  version paging;   //!< lowest version of paging system (deprecated)
  void* consolebase;//!< base address for video ram in text mode (0xb8000)
  word nbconsole;   //!< number of 80x25x2 text consoles (4)
  word future[7];   //!< reserved for future extensions
  char kernelname[12]; //!< filename/identifier of the kernel image
  /*!< this should only be used by SOS */
  char diskimage[12];  //!< filename/identifier of disk image 
  /*!< this should only be used by SOS - if a disk image has been 
   *   asked in kFlags.
   */
} kInitHeader;


//! header in a Small File System "directory"
typedef struct SFSheader{ 
  dword magic;  //!< entry type (FILE for regular files)
  int   lsize;  //!< amount of bytes to be loaded
  int   alloc;  //!< amount of bytes to be allocated for the file.
  int   entry;  //!< entry point.
} SFSheader;


extern struct SOSapi Sapi;
extern struct SOSptr Sptr;

//! displays a message. 
/*! the message is a null-terminated formatted string.
 *  \see http://clicker.sourceforge.net/docs/html/display_8h.html
 */
static void SOS_print(char *msg);
//! retreives a file in Small File System
static void *SOS_map(char *name,int *size);
//! select which console should be showed on screen
static void *SOS_show(int n);
//! returns the address of the kernel environment structure
static kInitHeader *SOS_env();
//! back to the Host system (DOS/BIOS/whatever)
static void SOS_exit();
//! emergency halt.
static void SOS_crash();

#ifdef __IA32__
__inline__ void SOS_print(char *msg)
{
	asm volatile ("call *%0" :: "m" (Sapi.print), "S" (msg));
}

__inline__ void *SOS_map(char *name,int *size)
{
	void *ret;
	/*	int s; */
	asm volatile("call *%3" :
		     "=a" (ret), "=c" (*size) :
		     "d" (name), "m" (Sapi.map));
	/*	*size=s;*/
	return ret;
}

__inline__ void *SOS_show(int n)
{
  void *ret;
  asm volatile("call *%2" :"=a" (ret): "0" (n), "m" (Sapi.show));
  return ret;
}

__inline__ kInitHeader *SOS_env()
{
  return Sapi.env;
}


__inline__ void SOS_exit()
{
#ifndef __PARANOIA__
  asm volatile("jmp *%0" :: "m" (Sapi.exit));
#else
  while(1) asm volatile("sti; hlt");
#endif
}

extern int SystemCrash;

#ifdef __USE_SOS_CRASH__
__inline__ void SOS_crash()
{
  SystemCrash=1;
  asm volatile("jmp *%0" :: "m" (Sapi.crash));
}
#else
#include <sys/io.h>
__inline__ void SOS_crash()
{
  SOS_show(1);
  *(char*)a2l(0xb9002)='S';
  *(char*)a2l(0xb9004)='O';
  *(char*)a2l(0xb9006)='S';

  outb(0x21,0xfd);
  while (1) {
    asm volatile("sti ; hlt");
  }
}
#endif
#endif /* __IA32__ */

#endif /* __SOS_H */
