extern "C" {
#include <sys/ktypes.h>
#include <c32/syscall.h>
}

#define STR(x) kernel::ustring(x,sizeof(x))
#define WORD(__w) (__w[0]+256*__w[1]+65536*__w[2]+65536*256*__w[3])

namespace kernel {
  unsigned const THISPROCESS=0;
  unsigned const OPEN=1;

  class ustring {
  public:
    const char* data;
    unsigned len;
    inline ustring(const char* d,unsigned l) {
      data=d;
      len=l;
    }
  };


  /* front end to the Kernel SeRVer resource class */
  class server {
private:
    unsigned handle;
  public:
    inline server(const ustring kdspath) {
      handle=
	syscall4(THISPROCESS,OPEN,WORD("KSRV"),
		 (unsigned)kdspath.data,kdspath.len,0);
    }
    inline server(const ustring kdspath, int preferences) {
      handle=
	syscall4(THISPROCESS,OPEN,WORD("KSRV"),
		 (unsigned)kdspath.data,kdspath.len,
		 preferences);
    }
    inline bool operator!(void) {
      return handle!=0;
    }
    inline unsigned invoke(unsigned event, void* message, unsigned mlen) {
      return syscall2(handle, event, (unsigned) message, mlen);
    }
  };


  /* front end to the Kernel NAMespace resource class */
  class namer {
  private:
    unsigned handle;
  public:
    bool success;
    inline namer(const ustring where) {
      syscall3(THISPROCESS,OPEN,WORD("KNAM"),
	       (unsigned)where.data,where.len);
    }
    inline unsigned lookup(ustring what) {
      unsigned retval;
      asm volatile("int $0x31":"=a"(success),"=b"(retval):
		   "0"(handle+0x10000),"1"(what.data),"c"(what.len));
      return retval;
    }
    inline bool operator!(void) {
      return handle!=0;
    }
  };

  class port {
  private:
    unsigned handle, id;
    static unsigned const PORT_GETID=1;
  public:
    inline port() {
      handle=syscall1(THISPROCESS,OPEN,WORD("port"));
      id=syscall1(handle,PORT_GETID,0);
    }
    inline unsigned int self(void) {
      return id;
    }
    inline void recv(unsigned *m0, unsigned *m1, unsigned *m2, unsigned *m3) {
      sysrecv4(handle,m0,m1,m2,m3);
    }
    inline void recv(unsigned *m0, unsigned *m1, unsigned *m2) {
      sysrecv3(handle,m0,m1,m2);
    }
    inline void recv(unsigned *m0, unsigned *m1) {
      sysrecv2(handle,m0,m1);
    }
    inline void recv(unsigned *m0) {
      sysrecv1(handle,m0);
    }
  };

}

#undef WORD
