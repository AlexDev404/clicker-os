#ifdef __TEST_COMPONENTS__
void testthread()
{
  enter(DBINIT,"SECOND TASK!");
  kprint("hello from thread %x\n",kCurrentTask);
  kprint("glocals @ %x\n",getGlocals());
  kprint("sysglocals @ %x\n",getSysGlocals());
  kprint("pid = %i -- thread@%x",
	getSysGlocals()->thread->pid,
	getSysGlocals()->thread);
  anykey();
  sign("returning...");
  leave();
  asm volatile("iret");
}
#endif

/**** modinit_h ****/
kStatus threadTest()
{
#ifdef __TEST_COMPONENTS__
  kThread *t;
  farptr fp;
  enter(DBINIT|DBMISC,"thread::test");
  sign("creating new thread...");
  anykey();
  t=threadCreate(&sysProcess,testthread, 0, NULL);
  if (t) {
    sign("got thread %x (tss=%x)\n",t,t->tss);
    sign("running...\n");
    fp.segment=t->tss;
    anykey();
    farCall(0,t->tss);
    sign("It works! i can't beleive it !!!\n");
    anykey();
  }
  leave();
#endif
}
