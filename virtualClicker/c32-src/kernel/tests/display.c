
//! tester le module DiSPlay
void testkprint()
{
#ifdef __TEST_COMPONENTS__
	int i;
	SOS_print ("starting Printtest\n\n");
	kprint("Hello World\n");
	kprint("Trying the Kernel-Print function:\n");
	kprint("%Cchanging %Cc%Co%Cl%Co%Cr%C",
		CON_COLOR(15,3),CON_COLOR(9,0),CON_COLOR(10,0),
		CON_COLOR(11,0),CON_COLOR(12,0),CON_COLOR(13,0),
		CON_COLOR(7,0));
	kprint("%Cmoving position...",CON_GOTO(12,12));
	kprint("drawing numbers: %x\n",0x12345678);
	kprint("output strings: \"%s\" (%x->%x)\n",
		"Hello World :)",
		"Hello World :)",strlen("Hello World :)"));
	for (i=0;i<20;i++) kprint("(%2i)",i);
	kprint(" ok.\n");
	for (i=1;i<10000;i*=2) kprint("(%i)",i);
	kprint(" ok.\n");
	kprint("console @%x\n",SOS_show(16));
	SOS_print ("Printtest done");
#endif
}

/**** modinit_h ****/
kStatus testEnhanced()
{
#ifdef __DSP_ENHANCED__
#ifdef __TEST_COMPONENTS__

  dspArea test={&smallBox,DA_ASCII,61,21,WHITE,2,9,1,1};
  int t[]={1,2,3,4,5,6,7,8};
  console con;
  dspArea test2={&con,DA_INT,0,20,CEYLAN<<4,4,2,sizeof(int),1};


  DbMsk&=~DBINT;

  enter(DBSUB,"testEnhanced");
  con=*((console*)SOS_show(16));

  SOS_show(1);
  sign("ready to test the enhanced features ?\n");
  anykey();


  sign("testing printbox...\n");
  printbox(&con,60,20,20,4,&smallBox);

  anykey();
  
  sign("testing lines...\n");
  {
    int k;
    for (k=0;k<70;k+=10)
      printbox(&con,k,10,10,10,&bigBox);
    anykey();
  }
  con.color=LBLUE;
  printbox(&con,40,10,20,10,&bigBox);
  
  printhline(&con,40,14,20,199,182,196);
  anykey();


  printvline(&con,45,10,4,209,193,179);
  printvline(&con,50,10,4,209,193,179);
  printvline(&con,55,10,4,209,193,179);
  printvline(&con,50,14,5,197,207,179);
  sign("console:%x\n",con.base);
  anykey();

  sign("testing printarea...\n");
  printarea(&con,&test2);
  anykey();
  sign("console:%x\n",con.base);
  printarea(&con,&test);
  anykey();

  kprint("%C",CON_GOTO(1,25));
  leave();
#endif
#endif
}

