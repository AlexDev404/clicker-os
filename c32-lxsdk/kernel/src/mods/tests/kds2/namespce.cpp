extern "C" {
#include <sys/global.h>
#include <sys/naming.h>
}

namespace ksyms {
     int kprint(char* fmt, ...);
}
namespace system {
	extern char* name;
	extern int version;
     extern int evolution;
	extern int release;
	namespace procman {
		extern void* queue;
	}
}

namespace ksyms {
	namespace kds {
		kdsValue lookup(void*,char*,void*);
	}
}

namespace koLib {
namespace set {
namespace _avl_{
int DTOR(void*);
}
}
}

using namespace ksyms;

int useless() {
  return koLib::set::_avl_::DTOR(NULL);
}

extern "C" {
int _hello() {ksyms::kprint("Hello, World!\n"); return 0;}
int _bye() {kprint("May the Sources Be with You\n"); return 0;}

int HelloOpen()
{
  kprint("Hello server running on %s %i.%i.%i\n",
	&(system::name),&(system::version),&(system::evolution),&(system::release));
  return 1;
}

int HelloClose()
{
  kprint("Shutting down Hello Server ...");
  return 1;
}

int init()
{
  kprint("KDS2 test module successfully initialised\n");
  if ((kds::lookup(0,"system.procman.queue",0).ptr)!=
	(&system::procman::queue)) {
     kprint("Oops : comparison between load-time %x and runtime %x isn't same",
	&system::procman::queue,
	kds::lookup(0,"system.procman.queue",0).ptr);
     return 0;
  }
  kprint("object inspection : avl::~avl @ %x\n",
	koLib::set::_avl_::DTOR);
  return 1;
}
}
