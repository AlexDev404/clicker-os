
/**** modinit_h ****/
kStatus pgTest()
{
#ifdef __TEST_COMPONENTS__
  int i,p;
  dword a;
  pgTable tbl;
  enter(DBINIT|DBPAGING,"paging::test");

  if (!paging) {
    kprint("no paging detected\n");
    return intleave(SUCCESS);
  }

  for (i=0;i<4;i++) {
    p=pgNewTable(NULL,NULL);
    if (p==-1) fail("cannot get 4 pageTables !?\n");
    sign("got adresses [%x..%x]\n",p<<22,((p+1)<<22)-1);
    anykey();
  }
    if (pgMapTable(&sysSpace,p,&tbl)) {
      sign("table mapped\n");
      a=pgGetZone(&tbl,1<<(i+1));
      sign("got %i pages zone @ %i",1<<(i+1),a);
      anykey();
      a=pgGetZone(&tbl,1<<(i+2));
      sign("got %i pages zone @ %i",1<<(i+2),a);
      pgGetZone(&tbl,1<<(i+3));
      anykey();
      sign("got %i pages zone @ %i",1<<(i+2),a);
      pgFreeZone(&tbl,a,1<<(i+2));
      anykey();
      sign("freed %i pages zone @ %i",1<<(i+2),a);
      pgFreeZone(&tbl,(a-(1<<(i+2)))-1,1<<(i+2));
      anykey();
      a=pgGetZone(&tbl,1<<(i+1));
      sign("got %i pages zone @ %i",1<<(i+1),a);
      anykey();
      a=pgGetZone(&tbl,1<<(i+1));
      sign("%i pages zone @ %i",1<<(i+1),a);
      anykey();

      pgUnmapTable(&tbl);
    }
#endif
  leave();
}


//      {"Paging - deeper test",INIT_STAGE4|INIT_MISC,pgTest},
