/****************************************************************
 ** BTREES records operations                                  **
 **------------------------------------------------------------**
 ** recFind(key,pos): looks up for a slot to put key           **
 ** recIns(n,pos): reserve n slots from pos                    **
 ** recDel(n,pos): removes n slots from pos                    **
 ** recWrt(rec,flag): write a record                           **
 ** recCopy(src,dst,n): copies records between nodes           **
 **------------------------------------------------------------**
 ** ATTENTION: file included by btree.c                        **
 **------------------------------------------------------------**
 ** Initial Release : Kris - WFS (1999)                        **
 ** Last Change: Pype - 1.11.00: ported to C, interface review **
 **              Pype - 5.11.00: adding recMove (a __inline__) **
 **  Pype - 13.11.01 : can produce some LOGs on error condition**
 ****************************************************************/


static void recCopy(setBtNode *snode, int spos, setBtNode *dnode, int dpos,
		    setBtInfos *nfo, int n);
static void recWrt(setBtNode *node, setBtInfos *nfo, int pos,
		   void *src, byte flag);
static kStatus recFind(setBtNode *node, setBtInfos *nfo, void *key,
		       int *pos, int l);
static kStatus recIns(setBtNode *node, setBtInfos *nfo, int n, int pos);
static int recDel(setBtNode *node, setBtInfos *nfo, int n, int pos);

#ifdef __PARANOIA__
extern int skiplevel;
void kdsShow(void*);

//---------------------------------------------------------------
//! compares all the records and check they're growing
//---------------------------------------------------------------
void recCheck(setBtNode *node, setBtInfos *nfo, char* why)
{
   int i=0;
   int res;


   for (i=node->sib[0]?0:1;i<node->items-1;i++) {
     if ((res=nfo->cmp(node->data+i*nfo->size,node->data+(i+1)*nfo->size))>=0) {
	enter(DBSUB|DBSTORE,"btreerec::check");

	log(KLOG_ERROR,0,"assertion %s failed on node %x[%i] = %i",why,node,i,res);
	sign("node[%i,%i]",node->flags, node->items,
		nfo->size*node->items, node->data);
	logBackTrace(NULL);
	skiplevel=-1;
	anykey();
	btShow(NULL,kdsShow);
	fatal(why);
     }
   }
   if (node->items<2 && node->items>1) {
     if ((res=nfo->cmp(node->data,node->data))) {
	enter(DBSUB|DBSTORE,"btreerec::check");

	log(KLOG_ERROR,0,"assertion %s failed on node %x[%i] = %i",why,node,i,res);
	sign("node[%i,%i][%ac]",node->flags, node->items,
		nfo->size*node->items, node->data);
	logBackTrace(NULL);
	logBackTrace(NULL);
	skiplevel=-1;
	anykey();
//	fatal(why);
	leave();

     }
   }
}

#endif

//---------------------------------------------------------------
//! moves n records from src.poes to dst.pos
//---------------------------------------------------------------
static __inline__
void recMove(setBtNode *src,int spos, setBtNode *dst, int dpos,
	     setBtInfos *nfo, int n)
{
  recIns(dst,nfo,n,dpos);
  recCopy(src,spos,dst,dpos,nfo,n);
  recDel(src,nfo,n,spos);
#ifdef __PARANOIA__
  recCheck(src,nfo,"recmove(src)");
  recCheck(dst,nfo,"recmove(dst)");
#endif
}




//----------------------------------------------------------------------------
//! copies records from snode[sp..sp+n] to dnode[dp..dp+n]
/*! The two blocs must have the same "structure" defined by NFO. They are
 *  also assumed to be distinc (we don't support overlaps)
 *  Flags copy will only take place if BOTH blocs have a flag-space
 *///-------------------------------------------------------------------------
void recCopy(setBtNode *snode, int spos, setBtNode *dnode, int dpos, 
	     setBtInfos *nfo, int n)
{
  void *src=snode->data+nfo->size*spos;
  void *dst=dnode->data+nfo->size*dpos;

  memcpy(dst,src,n*nfo->size);
#ifdef __USE_FLAGS__
  if ((snode->flags & BT_HASFLAGS) && (dnode->flags & BT_HASFLAGS)) {
    memcpy(dnode->data+nfo->size*nfo->max+dpos,
	   snode->data+nfo->size*nfo->max+spos,
	   n);
  }
#endif
#ifdef __PARANOIA__
  recCheck(snode,nfo,"reccopy(src)");
  recCheck(dnode,nfo,"reccopy(dst)");
#endif

}

//------------------------------------------------------------------
//! write a record at position POS
/*! The record is made of a pointer to informations and a byte of
 *  FLAGS. if BT_HASFLAGS is not set, that byte is ignored
 *///---------------------------------------------------------------
void recWrt(setBtNode *node, setBtInfos *nfo, int pos, void *src, byte flag)
{
  void *dst=node->data+nfo->size*pos;
  memcpy(dst,src,nfo->size);
#ifdef __USE_FLAGS__
  if (node->flags & BT_HASFLAGS) {
    byte *d=node->data+nfo->size*nfo->max+pos;
    *d=flag;
  }
#endif
#ifdef __PARANOIA__
  sign("written: %x[%i]<-%x(%ac)\n",node,pos,src,nfo->size,src);
#endif

}
    

//---------------------------------------------------------------
//! finds a slot that matches a key in a block
/*! We use binary search
 *  Search interval is [low..high[
 *  nfo and node hold all needed infos
 *  l parameter tells wich is the lower bound of the search, 
 *  this allows us to have the same behaviour for index & datas
 *  nodes.
 *///------------------------------------------------------------
kStatus recFind(setBtNode *node, setBtInfos *nfo, void *key, int *pos, int l)
{
  int low=l, high=node->items, mid;    // search boundaries
  int res=-1;                          // comparison result

  enter(DBSTORE|DBMISC,"btree::recFind");

  sign("searching in node %x(#%i)-",node,node->items);
#ifdef __REAL_PARANOIA__
  recCheck(node,nfo,"recfind");
#endif
  while(low<high) {
    mid=low+(high-low)/2;
    sign("[%i-<%i>-%i]",low,mid,high);
    res=nfo->cmp(node->data+mid*nfo->size,key);
    if (res==0) {
      sign("-found\n");
      low=mid; high=mid;
    }
    else if (res<0) {      /* found a key to small */
      sign("k"); low=mid+1;
    } else {      /* found a key too big */
      sign("K"); high=mid;
    }
  }
  sign("search ended @ %i",low);
  *pos=low;
  return intleave((res)?FAIL:SUCCESS);
}

//-----------------------------------------------------------------
//! reserve N slots in the block
/*! If there are N free slots in the _node_, this function will
 *  move the busy slots from _pos_ by _n_
 *  We don't use memcpy because of overlaps
 *///--------------------------------------------------------------
kStatus recIns(setBtNode *node, setBtInfos *nfo, int n, int pos)
{
  int i;
  void *src=node->data+((node->items-1)*nfo->size);
  void *dst=src+n*nfo->size;
  /* checking */
  if (node->items+n > nfo->max) {
    log(KLOG_SEVERE,0,"trying to alloc slots in full btree node %x",node);
    return FAIL;
  }
  /* moving items */
  for(i=node->items-1;i>=pos;i--) {
    memcpy(dst,src, nfo->size);
    dst-=nfo->size; src-=nfo->size;
  }
#ifdef __PARANOIA__
	/* wiping freed space */
  memset(node->data+pos*nfo->size,0x5a,n*nfo->size);
#endif
#ifdef __USE_FLAGS__
  if (node->flags & BT_HASFLAGS) {
    char *s=node->data+(nfo->max * nfo->size)+pos;
    char *d=s+n;
    for(i=pos;i<node->items;i++)
      *(d++)=*(s++);
  }
#endif
  node->items+=n;
  return SUCCESS;
}
//---------------------------------------------------------------------
//! removes N records from position POS.
/*! returns amount of remaining records in the block.
 *///------------------------------------------------------------------
int recDel(setBtNode *node, setBtInfos *nfo, int n, int pos)
{
  int i;
  void *dst=node->data+(pos*nfo->size);
  void *src=dst+n*nfo->size;
  /* checking */
  if (node->items < n) {
    sign("WARNING: corrected n in recDel");
    n=node->items;
  }
  /* moving items */
  for(i=pos;i<node->items;i++) {
    memcpy(dst,src, nfo->size);
    dst+=nfo->size; src+=nfo->size;
  }
#ifdef __USE_FLAGS__
  if (node->flags & BT_HASFLAGS) {
    char *d=node->data+(nfo->max * nfo->size)+pos;
    char *s=d+n;
    for(i=pos;i<node->items;i++)
      *(d++)=*(s++);
  }
#endif
  node->items-=n;
#ifdef __PARANOIA__
  recCheck(node,nfo,"recDel");
#endif
  return node->items;
}
