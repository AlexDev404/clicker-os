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

using namespace ksyms;

extern "C" {
int _hello() {ksyms::kprint("Hello, World!\n"); return 0;}
int _bye() {kprint("May the Sources Be with You\n"); return 0;}

int HelloOpen()
{
  kprint("Hello server running on %s %i.%i.%i\n",
	&system::name,&system::version,&system::evolution,&system::release);
}

int HelloClose()
{
  kprint("Shutting down Hello Server ...");
}

int init()
{
  kprint("KDS2 test module successfully initialised\n");
  if (kds::lookup(0,"system.procman.queue",0).ptr!=
	system::procman::queue) return 0;
  return 1;
}
}