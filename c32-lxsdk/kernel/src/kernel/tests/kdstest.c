#include <version.h>
#include <sys/display.h>

typedef struct _entry {
  char *name;
  kdsBindingFlag flag;
  kdsValue value;
} _entry;

#define STR(x) KDS_ATOMIC|KDSA_ALPHA, {str: x}
#define INT(x) KDS_ATOMIC|KDSA_INT, {i: x}
#define SET KDS_SET
#ifdef __TEST_COMPONENTS__
_entry testAdd[]={
  {"systest",SET},
  {"systest.name",STR(SYSTEM_NAMESTRING)},
  {"systest.version",INT(SYSTEM_VERSION)},
  {"systest.evolution",INT(SYSTEM_EVOLUTION)},
  {"systest.release",INT(SYSTEM_RELEASE)},
  {""}
};
#endif

/**** modinit_h ****/
kStatus kdsTest()
{
#ifdef __TEST_COMPONENTS__
  int i;
  enter(DBMAIN,"kdsTest");

  for (i=0;*(testAdd[i].name);i++) {
    sign("registering %s",testAdd[i].name);
    anykey();
    kdsRegister(NULL,testAdd[i].name,testAdd[i].flag,testAdd[i].value);
  }
  sign("all registrations performed\n");
  anykey();

  for (i=0;*(testAdd[i].name);i++) {
    sign("looking up for %s",testAdd[i].name);
    anykey();
    kdsLookup(NULL,testAdd[i].name,NULL);
  };
  sign("now, the full test\n");
  anykey();
  
  kprint("Welcome to %s version %i.%i.%i\n KDS system activated\n",
	  kdsLookup(NULL,"systest.name",NULL),
	  kdsLookup(NULL,"systest.version",NULL), 
	  kdsLookup(NULL,"systest.evolution",NULL),
	  kdsLookup(NULL,"systest.release",NULL));
  leave();
#endif
  return SUCCESS;
}
