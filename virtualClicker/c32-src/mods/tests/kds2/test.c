/* -- slang -- */
/**
 * A stupid test module that shows "hello world" on screen
 */
#include <sys/global.h>
#include "slang.h"

server("test","hello")
     _private_ int x;
_open_ HelloOpen();
_close_ HelloClose();
implements("default")
     method ("hello") _hello();
     method ("bye") _bye();
end
end

service("hello","default")
     interface("default",{"hello","bye"});
end

