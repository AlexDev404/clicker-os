/**
 * A stupid test module that shows "hello world" on screen
 */
@plugin "client.pl","symbols.pl"

#include <sys/display.h>

group "services-var.hello" {
  char* import("hello") oldhello;
  char* import("bye")    oldbye;
  char* export("hello") hello="Hello World";
  char* export("bye")    bye="Have a lot of fun";
}
group "system" {
  char* import("name")    sysname;
  int import("version")   sysver;
  int import("evolution") sysev;
  int import("release")   sysrel;
}

using "hello":default as hello;

server "hello" {
  on open() {
    enter(DBINIT,"hello::open");
    kprint("\n\nhello server starting\n");
    kprint("Welcome to %s %i.%i.%i\n",sysname,
	   sysver,sysev,sysrel);
    if (oldhello) hello=oldhello;
    if (oldbye) bye=oldbye;
    return intleave(SUCCESS);
  }
  on close() {
    enter(DBINIT,"hello::close");
    kprint("hello server closing\n");
    return intleave(SUCCESS);
  }

  implements default {
    method hello() {
      kprint("%s\n",hello); 
      return KDSE_OK;
    }
    method bye() {
      kprint("%s\n",bye); 
      return KDSE_OK;
    }
  }
}

kStatus init() { 
  kprint("Test module initialized\n");
  return SUCCESS;
}

