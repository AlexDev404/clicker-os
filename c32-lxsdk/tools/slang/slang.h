#include <sys/kds.h>
/* here come the reserved words for SLANG support. the empty-macros will
   allow the C preprocessor to remove them from the sourcecode.
*/

#define symbols
#define export(x)
#define end
#define server(x,y)
#define endserver
#define group(x)
#define endgroup
#define _open_ kStatus
#define _close_ kStatus
#define _respawn_ kStatus
#define _sleep_ void 
#define _wakeup_ void
#define _private_
#define const(x,y)
#define service(x,y)
#define interface(x, a...)
#define clean
#define extends(x)
#define implements(x)
#define method(x) int
#define import(x)
#define client(x,y) kdsClient*
