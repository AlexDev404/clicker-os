/******************************************************************************
 ** File included by src/kernel/modules.c
 ** this holds the test-module load function called by init().
 **--------------------------------------------------------------------------**
 ** Initial release : pype - 27.06.01 - CTRL-W-Y from modules.c
 *****************************************************************************/

#include <sys/kalloc.h>

/**** modinit_h ****/
kStatus modTest()
{
  char *names[3]={"hello","bye",NULL};
  kdsProcPtr *methods[3];
  kdsClient *c;
  kStatus ok=SUCCESS;

  enter(DBSUB,"mod::test");
  sign("memory test: ");
    
  kfree(kalloc(KMEM_KERNEL,65536));
  sign("KERNEL:ok,");anykey();
  kfree(kalloc(KMEM_KDS,65536));
  sign("KDS:ok,");anykey();
  kfree(kalloc(KMEM_USER,65536));
  sign("USER:ok.\n");
  anykey();

  kprint("microKernel == %s\n",
	  kdsLookup(NULL,"system.modules.microKernel$",NULL).str);

  sign("module load test");
  if ( (ok=modLoad("test\0\0\0\0",NULL)) ) {
    sign("becoming client of hello...\n");
    anykey();
    c=kdsAddClient((kdsService*)_kds("services.hello").ptr,
		   "default",names,methods);
    if (c) {
      sign("invoquing hello...\n");
      anykey();
      if (kdsInvoque(c,0,NULL)!=KDSE_OK) {
	errlog(KLOG_ERROR,0,"modtest: cannot invoque test:hello");
      } else {
	sign("invocation sucessful\n");
	sign("sending bye...\n");
	anykey();
	if (kdsSend((kdsService*)_kds("services.hello").ptr,
		    "default:bye",NULL)!=KDSE_OK) {
	  errlog(KLOG_ERROR,0,"modtest: cannot send message hello");
	} else {
	  sign("successfully sent\n");
	  sign("unregistering...\n");
	  kdsUnregisterClient(c);

	  kprint("TestModule == %s\n",
		 kdsLookup(NULL,"system.modules.TestModule$",NULL).str);

	  sign("module remove test");
	  modRemove("TestModule");
	  anykey();
	}
      }
    } else errlog(KLOG_ERROR,0,"cannot add client");

  }
  sign("module test removed (ok=%i)",ok);
  return intleave(ok);
}

