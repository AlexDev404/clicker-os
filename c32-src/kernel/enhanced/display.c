/*******************************************************************
 ** Name: Display enhancement                                     **
 ** Status: Module to be                                          **
 **---------------------------------------------------------------**
 ** last debug : 3.8.1 : byte area remains in given bounds        **
 *******************************************************************/


dspBoxPattern smallBox={
  0xc4,0xc4,0xb3,0xb3,0xda,0xbf,0xc0,0xd9
};

dspBoxPattern bigBox={
  205,205,186,186,201,187,200,188
};


/**********************************************************
 ** ADVANCED FUNCTIONS (boxes and area viewers)          **
 **------------------------------------------------------**
 ** This is present in kernel only TEMPORARY. will be    **
 ** turned into in a module asap.                        **
 **********************************************************/

char buff[256];

void printbox(console *con,char x, char y, char w, char h, dspBoxPattern *ptrn)
{
/*  char buffer[((x>y)?x:y)+1];*/

  int p=0;
  enter (DBNFO,"dsp:printbox");

  sign("console is @%x\n",con->base);
  sign("preparing buffer\n");
  buff[0]=ptrn->ulc;
  for (p=1;p<w-1;p++) buff[p]=ptrn->upbar;
  buff[p++]=ptrn->urc;
  buff[p--]=0;
  sign("top [%s]",buff);
  kprintc(con,"%C%s",CON_GOTO(x,y),buff);
  for (p=1;p<w-1;p++) buff[p]=ptrn->dnbar;
  buff[0]=ptrn->dlc;
  buff[p]=ptrn->drc;
  sign(" bottom [%s]",buff);
  kprintc(con,"%C%s",CON_GOTO(x,y+h-1),buff);

  buff[0]=ptrn->lfbar;
  buff[p]=ptrn->rgbar;
  for (p=1;p<w-1;p++) buff[p]=' ';

  sign("body [%s]",buff);
  for (p=y+h-2;p>y;p--)
    kprintc(con,"%C%s",CON_GOTO(x,p),buff);

  leave();
}

/*! Shows a memory area content through a given filter.
    See the dspArea structure definition for more infos.
*/
void printarea(console *con,dspArea *a)
{
  //! filters for existing dspAtoms
  static char* filters[]={"x","%c","%2x","%4x","%x"};
  char buff[a->colpad+4];
  int x=a->x, y=a->y;
  int r,c;
  int flen;
  void *data=a->data;

  enter (DBNFO,"dsp:printarea");

  sign("o console @%x\n",con->base);
  sign("o preparing filter...\n");

  flen=strlen(filters[a->basetype]);
  memcpy(buff,filters[a->basetype],flen+1);

  for (c=0;c<a->colpad;c++)
    buff[c+flen]=' ';

  buff[c+flen]=0;
  sign("filter is [%s]\n",buff);
  sign("o printing ");
  kprintc(con,"%C",CON_COLOR(a->color&0x0f,a->color>>4));
  sign("(color set to %2x)",a->color);
  if (a->basetype==DA_ASCII || a->basetype==DA_BYTE) {
    for (r=0;r<a->nbrows; r++) {
      kprintc(con,"%C",CON_GOTO(x,y));
      for (c=0;c<a->nbcols;c++) {
	kprintc(con,buff,*((byte*)data));
	data+=a->datasize;
      }
      y++;
  }
  } else {
  for (r=0;r<a->nbrows; r++) {
    kprintc(con,"%C",CON_GOTO(x,y));
    for (c=0;c<a->nbcols;c++) {
      kprintc(con,buff,*((dword*)data));
      data+=a->datasize;
    }
    y++;
  }
  }
  sign("done\n");
  leave();
}

void printhline(console *con,char x,char y,char len,
		char stx,char etx,char txt)
{
  char buf[len+1];
  int i;

  enter (DBNFO,"dsp:printhline");
  buf[0]=stx;buf[len-1]=etx;buf[len]=0;
  for (i=len-3;i>=0;i--)
	buf[i+1]=txt;
  kprintc(con,"%C%s",CON_GOTO(x,y),buf);
  leave();
}

void printvline(console *con,char x,char y,char len,
		char stx,char etx,char txt)
{
  char buf[len*3+3];
  int i;

  enter (DBNFO,"dsp:printvline");
  buf[0]=stx;buf[1]=CONCODE_DN;buf[2]=CONCODE_LF;

  for (i=3;i<len*3;i+=3) {
	buf[i]=txt;
	buf[i+1]=CONCODE_DN;
	buf[i+2]=CONCODE_LF;
  }
  buf[i++]=etx;buf[i]=0;
  sign("line is [%ac]\n",len*3+1,buf);
  kprintc(con,"%C%s",CON_GOTO(x,y),buf);
  leave();
}

