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
_entry __test_Add[]={
  {"systest",SET},
  {"system.name",STR(SYSTEM_NAMESTRING)},
  {"system.version",INT(SYSTEM_VERSION)},
  {"system.ev0lution",INT(SYSTEM_EVOLUTION)},
  {"system.release",INT(SYSTEM_RELEASE)},
  {""}
};
#endif

/**** obsolete modinit_h ****/
kStatus kdsTest()
{
#ifdef __TEST_COMPONENTS__
  int i;
  enter(DBMAIN,"kdsTest");

  for (i=0;*(__test_Add[i].name);i++) {
    kStatus ok;
    sign("registering %s",__test_Add[i].name);
    anykey();
    ok=kdsRegister(NULL,__test_Add[i].name,__test_Add[i].flag,__test_Add[i].value);
    sign("=>%i\n",ok);
  }
  sign("all registrations performed\n");
  anykey();

  for (i=0;*(__test_Add[i].name);i++) {
    int ok;
    sign("looking up for %s",__test_Add[i].name);
    anykey();
    ok=kdsLookup(NULL,__test_Add[i].name,NULL).i;
    sign("=>%x",ok);
  };
  sign("now, the full test\n");
  anykey();
  
  kprint("Welcome to %s version %i.%i.%i\n KDS system activated\n",
	 kdsLookup(NULL,"system.name",NULL),
	 kdsLookup(NULL,"system.version",NULL), 
	 kdsLookup(NULL,"system.ev0lution",NULL),
	 kdsLookup(NULL,"system.release",NULL));
    
  leave();
#endif
  return SUCCESS;
}
