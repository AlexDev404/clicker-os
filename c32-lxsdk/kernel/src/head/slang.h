/******
 **  here come the reserved words for SLANG support. the empty-macros will
 **  allow the C preprocessor to remove them from the sourcecode.
 **----
 ** last change : 21.2.1 : if __NO_SLANG__ is defined, removes the slang and
 ** continue normally.
*/


#ifdef __NO_SLANG__

#undef symbols
#undef export
//(x)
#undef end
#undef server
//(x,y)
#undef endserver
#undef group
//(x)
#undef endgroup
#undef _open_
#undef _close_
#undef _respawn_
#undef _sleep_
#undef _wakeup_
#undef _private_
#undef const
//(x,y)
#undef service
//(x,y)
#undef interface
//(x,a...)
#undef clean
#undef extends
//(x)
#undef implements
//(x)
#undef method
//(x)
#undef import
//(x)
#undef client
//(x,y...)
#undef __NO_SLANG__

#else
#include <sys/kds.h>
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
#ifdef __KDS_SERVER_INSTANCE__
#define _private_ the_use_of_private_is_obsolete_in_kds_2
#else
#define _private_
#endif
#define _thread_(x) struct kThread*
#define _queue_(x) struct kQueue*
#define const(x,y)
#define service(x,y)
#define interface(x,a...)
#define clean
#define extends(x)
#define implements(x)
#define method(x) int
#define import(x)
#define objexp(x)
#define client(x,y...) kdsClient*

#endif
#ifndef LOCAL
#define LOCAL (void*)0x5e1f5e1f
#endif
