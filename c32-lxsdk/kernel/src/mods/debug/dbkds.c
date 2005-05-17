/************************************************************************
** GOAL: allow browsing within KDS by the mean of an information pannel**
**      It can display, within a given NAMER, up to 48 names and let   **
**      you enter a sub-set of names by pressing [ENTER].              **
**	[HOME] will bring you one step back and [END] to the root.    **
**---------------------------------------------------------------------**
** TODO : v include '*' and '?' support (as soon as supported by KDS)  **
**        v really highlight the item                                  **
**        x allow one-step move back in addition to [HOME]             **
**        - support sets larger than 48 nodes by scrolling             **
**  This component *really* need in-depth refactoring ...              **
**---------------------------------------------------------------------**
** Initial Release : Pype 01.02.01 (quick & dirty release)             **
** Last Debug : 'parent' on subset-in-object			       **
** Last Change: -nope-					       **
************************************************************************/
@plugin "client.pl"

client "sys.showinfo":basic as nfo;
client "display":box as print;

#include <sys/kds.h>
#include <koLib/cursor.h>
#include <koLib/strbuff.h>
#include <sys/domains.h>

#include "noexport.h"

kdsNamer *currNamer=NULL;
kdsNamer *rootnamer=NULL;

//! the current highlighted symbol (for additionnal infos)
/*! \see dbknRefreshCurrent
 */
kdsBinding currBinding;

char path[256];
char *displayedNames[48];
char suffix[256];

int kdsPannel;




// list of known types 
char *types[]={
  "Invalid", "Object ", "Subset ", "Serial ",
  "pointer", "integer", "string ", "#######"
};

// value class for an 'OBJECT' type -- deprecated
char *sysobject_classes[]={
  "none","data","obj.","clss"
};

// user-level access rights -- not yet used
char *kdsUserAccess[]={
  "---","r--","rw-","all"
};

// selected item, amount of available items on screen
int currIndex=0,maxIndex=0;

void dbKdsNaming(console *con);

/** we use a special capture function that makes the wrapper KMEM_KERNEL
 *  no choice but doing this since we want the panel to work regardless
 *  of the process that uses it.
 */
static inline kdsNamer* _captureWrapper(kdsNamer* n) {
  if (n->flags&KDS_WRAPPED) {
    kdsWrapped *w=kalloc(KMEM_KERNEL,sizeof(*w));
    log(KLOG_DEBUG,0,"dbkn: capture %s@%x as %x",
	n->dom->name,n,w);
    w->namer=*n;
    w->wrapper.attach->d.fct=NULL;
    w->wrapper.attach=NULL;
    w->namer.parent=currNamer;
    memcpy(((void*)n)-8,"BLOC",4);
    kfree(n);
    return &w->namer;
  }
  return n;
}

static inline void _releaseWrapper(kdsNamer* n) {
  if (n->flags&KDS_WRAPPED) {
    kfree(n);
  }
}



//! reads the current item again and refreshs currBinding
/*! a 'stringbuffer' is needed to allow object to drop information for 
 *  later retrieval.
 */
void dbknRefreshCurrent(console *con)
{
  byte b;
  static char request[512];
  mkStringBuffer(response,80);
  sDefine(&response);

  enter(DBMISC|DBSUB|DBNFO,"dbkn::refreshCurrent");
  sign("checking indexes...\n");

  if (maxIndex) {
    int l;
    if (currIndex>=maxIndex) currIndex=0;
    if (currIndex<0) currIndex=(maxIndex)?maxIndex-1:0;
    sign("building binding copy for %s in %x...",
	 displayedNames[currIndex],currNamer);
    sign("kdsLookup = %x\n",*kdsLookup);

    /** we may be browsing an object, which then means the currNamer
     *  is not pointing right towards the items listed. E.g. instead
     *  of listing (currNamer,"*"), we're listing (currNamer,suffix)
     *  where suffix would be "object.*"
     *  So instead of requesting xyz, we should request object.xyz
     */
    if (suffix) {
      l=strlen(suffix);
      memcpy(request, suffix, l);
    } else {
      l=1;
    }
    memcpy(request+l-1, displayedNames[currIndex],
	   strlen(displayedNames[currIndex])+1);
      
    /** updates the current binding with lookup results */
    currBinding.value=kdsLookup(currNamer, request, &b);
    sign("returns [%i]",b);
    currBinding.key.full=maxIndex?displayedNames[currIndex]:NULL;
    currBinding.key.kdsFlags=b;
   
    /** repaint the current item according to its type */
    kprintc(con,"%C%C%s%C",CON_GOTO(2+(currIndex/16)*18,4+(currIndex%16)),
	    CON_COLOR(((currBinding.key.kdsFlags&KDS_TYPEMASK)==KDS_SET)?WHITE:
		      ((currBinding.key.kdsFlags&KDS_TYPEMASK)==KDS_OBJECT)?
		      (currNamer->oracle?LCEYLAN:CEYLAN):YELLOW,BLACK), 
	    displayedNames[currIndex],
	    CON_COLOR(LGREY,BLACK));
    
  }
  sDismiss();
  leave();
}


//! Refreshes the list of viewed names
/*! We use a CURSOR to browse the set. If more than 48 items are
    present, last won't be viewable

    maxIndex<-first free slot
    displayedNames[0..maxIndex] <- read names

    Once the refresh is done, the cursor is destroyed.
*/
void dbknRefreshAll()
{
  int i;
  enter(DBSUB|DBNFO|DBMISC,"dbkn::refresh");
  sign("wiping all names...\n");
  for (i=0;i<16*3;i++)
    displayedNames[i]=NULL;
  sign("mapping symbols set for namer %x\n",currNamer);
  i=0;
  if (currNamer) {
    struct xsetcursor_object *c;
    kdsBinding *b=NULL;

    sign("namer->store=%x\n",currNamer->store);
    sign("suffix is now [%s]",suffix);
    c=kdsLookup(currNamer,suffix,NULL).ptr;
    if (c) {
    sign("extracting from vset");
    for (i=0,b=c->_class->move(c,SET_SEEKBOF);i<16*3 && b;
	 b=c->_class->move(c,SET_SEEKNEXT)) {
      
      displayedNames[i]=b->key.full;
      kaStep("[%i] %x",i,b->key.full);
      if (displayedNames[i]) i++;
      sign(".");
    }
    sign("releasing cursor\n");
    c->_class->kill(c);
    }
  }
  sign("done\n");
  maxIndex=i;
  leave();
}

//! Displays the information pannel for the current set
void dbknSidePannel(console *con)
{
  enter(DBSUB|DBNFO|DBMISC,"dbkn::SidePannel");
  kprintc(con,"%Ccur=%x",CON_GOTO(67,6),currNamer);
  kprintc(con,"%Cseq=%x",CON_GOTO(67,7),currNamer?currNamer->serial:0);
  if (currNamer && currNamer->store) {
    kprintc(con,"%Cstore:",CON_GOTO(67,9));
    kprintc(con,"%C nb=%x",CON_GOTO(67,10),kdsCountItems(currNamer));
    if (!(currNamer->flags&KDS_WRAPPED)) {
      kprintc(con,"%Cmax=%x",CON_GOTO(67,11),currNamer->store->vclass->maxitems);
      kprintc(con,"%Cset@%x",CON_GOTO(67,12),currNamer->store->set);
    } else kprintc(con,"%Cwrapped",CON_GOTO(67,11));
  } else kprintc(con,"%Cremote",CON_GOTO(67,9));

  kprintc(con,"%Croot@%x",CON_GOTO(67,20),rootnamer);
  kprintc(con,"%Cup@%x",CON_GOTO(67,13),currNamer->parent);
  leave();
}


//! Displays information sub-pannel for the higlighted symbol
/*! Generic information (full name & type)
 *    The displayed value depends on the KDS-type.
 */
void dbknBottomPannel(console *con)
{
  int i;
  int klen;

  enter(DBSUB|DBNFO|DBMISC,"dbkn::BottomPannel");

  if (maxIndex) {
    kprintc(con,"%CFull name:%s",CON_GOTO(2,20),currBinding.key.full);
    klen=strlen(currBinding.key.full);
    printHline(con,12+klen,20,
	       66-klen,196,196,196);
    kprintc(con,"%C",CON_GOTO(2,21));
    for (i=2;i<78;i++) kprintc(con," ");
    kprintc(con,"%C",CON_GOTO(2,22));
    for (i=2;i<78;i++) kprintc(con," ");
    kprintc(con,"%Cconstant = %c -- type = %s -- value =",
	    CON_GOTO(2,21),(currBinding.key.kdsFlags & KDS_CONSTANT)?'Y':'N',
	    types[currBinding.key.kdsFlags & KDS_TYPEMASK]);
    
    
    
    switch(currBinding.key.kdsFlags & KDS_TYPEMASK) {
    case KDS_ATOMIC | KDSA_POINTER:
      kprintc(con,"0x%x (deref=0x%x)",currBinding.value.i,
	      (currBinding.value.i>4096 && l2a(currBinding.value.ptr)<0x00400000)
	      ?*(int*)currBinding.value.i:0xdeadbeef);
      break;
    case KDS_SERIAL:
    case KDS_ATOMIC | KDSA_INT:
      sign("showing integer\n");
      kprintc(con,"0x%x",currBinding.value.i);
      break;
    case KDS_ATOMIC | KDSA_ALPHA:
      sign("showing string\n");
      kprintc(con,"\"%s\"",currBinding.value.str);
      break;
    case KDS_OBJECT: {
      char request[klen+2];
      byte status;
      char *resp=NULL;
      mkStringBuffer(response,80);
      sDefine(&response);
      
      memcpy(request, currBinding.key.full, klen);
      request[klen]='$';
      request[klen+1]=0;
      
      kprintc(con,"@0x%x",currBinding.value.i);
      
      resp=kdsLookup(currNamer,request,&status).str;
      
      
      kprintc(con,"%C%s",CON_GOTO(2,22),
	      (status==(KDSA_ALPHA|KDS_ATOMIC))?resp:"<tostring() not supported>"
	      );
      break;
    }
    case KDS_SET:    {
      kdsNamer *x;
      kprintc(con,"@0x%x",currBinding.value.i);
      if ( (x=currBinding.value.set) ) {
	sign("showing set@%x (store@%x)\n",x,x->store);
	if (x->flags&KDS_WRAPPED) {
	  kprintc(con,"%C{ user=%s, <remote to %s@%x> }",
		  CON_GOTO(2,22),
		  kdsUserAccess[x->flags & KDS_ACCESSMASK],
		  x->dom->name,((kdsWrapped*)x)->wrapper.reference
		  );
	} else {
	  kprintc(con,"%C{ user=%s, reversed index=%c, serial=%x, %i entries}",
		  CON_GOTO(2,22),
		  kdsUserAccess[x->flags & KDS_ACCESSMASK],
		  (x->flags & KDS_HAS_REVERSE_INDEX)?'Y':'N',
		  x->serial,
		  x->store?x->store->items:-1);
	}
      }
      break;
    }
    default:
      kprintc (con,"{ no value }");
    }
    sDismiss();
  }
  leave();
}

//! displays the list of known names.
void dbknNamesList(console *con) {
  char name[17];
  int i,j;

  enter(DBSUB|DBNFO|DBMISC,"dbkn::namesList");
  sign("displayedNames @ %x",displayedNames[0]);
  for (j=0;j<3;j++)
    for (i=0;i<16;i++) {
      kprintc(con,"%C                 ",CON_GOTO(2+j*18,4+i));
      if (displayedNames[(j<<4)+i]) {
	memcpy(name,displayedNames[(j<<4)+i],16);
	name[16]=0;
	kprintc(con,"%C%s",CON_GOTO(2+j*18,4+i),displayedNames[(j<<4)+i]);
	sign(".");
	anykey();

      }
    }

  leave();
}

//------------------------------------------------------------------
// ACTIONS of Infoshower system
//------------------------------------------------------------------


static void _moveUp(console *con, char k)
{
  enter(DBMISC|DBSUB|DBNFO,"dbkn::moveUp");
  kprintc(con,"%C%C%s",CON_GOTO(2+(currIndex/16)*18,4+(currIndex%16)),
	  CON_COLOR(LGREY,BLACK), displayedNames[currIndex]);
  currIndex--; 
  dbknRefreshCurrent(con);
  dbknBottomPannel(con);
  leave();
}


static void _moveDn(console *con, char k)
{
  enter(DBMISC|DBSUB|DBNFO,"dbkn::moveDn");
  kprintc(con,"%C%C%s",CON_GOTO(2+(currIndex/16)*18,4+(currIndex%16)),
	  CON_COLOR(LGREY,BLACK), displayedNames[currIndex]);
  currIndex++;
  dbknRefreshCurrent(con);
  dbknBottomPannel(con);
  leave();
}


static void _enter(console *con, char k)
{
  kdsValue v;
  byte b;
  enter(DBMISC|DBSUB|DBNFO,"dbkn::enter");

  /** make sure we have up to date binding */
  dbknRefreshCurrent(con);
  v=currBinding.value;
  b=currBinding.key.kdsFlags & KDS_TYPEMASK;

  if ((b & KDS_TYPEMASK)==KDS_SET ||
      (b & KDS_TYPEMASK)==KDS_OBJECT) {
    /** [ENTER] only makes sense on subsets & objects */
    int l=strlen(path);
    int l2=strlen(displayedNames[currIndex]);

    sign("updating pathname to %s.%s\n",path,displayedNames[currIndex]);
    if (l<80) {
      if (currNamer!=rootnamer) {
	path[l]='.';
	memcpy(&(path[l+1]),displayedNames[currIndex],((l+l2<80)?l+l2:80)-l+1);
      } else {
	memcpy(&(path[l-1]),displayedNames[currIndex],((l+l2<80)?l+l2:80)-l+1);
      }
    }


    if ((b&KDS_TYPEMASK)==KDS_SET && v.set) {
      /** entering a subset */
      kaStep("moving current Namer %x->%x\n",currNamer,v.set);
      currBinding.key.kdsFlags=KDS_INVALID;
      currNamer=_captureWrapper(v.set);
      suffix[0]='*'; suffix[1]=0;
    } else {
      /** entering an object */
	/* suffix is
	 * - "*" string
	 * - "path.to.object.*"
	 * unlike the path, we don't need to add a "."
	 * we just have to replace "*" with "<name[index]>.*"
	 */
	int l=strlen(suffix);
	int l2=strlen(displayedNames[currIndex]);
	sign("moving to object\n");
	if (l+l2<256) {
	  memcpy(&(suffix[l-1]),
		   displayedNames[currIndex],
		   l2+1);
	  suffix[l+l2-1]='.';
	  suffix[l+l2]='*';
	  suffix[l+l2+1]=0;
	}
	sign("suffix is now [%s]\n",suffix);
	log(KLOG_DEBUG,0,"suffix is now [%s]",suffix);

    }

    sign("refreshing...\n");
    currIndex=0;
    currBinding.key.kdsFlags=KDS_INVALID;
    dbKdsNaming(con);
  } else {
    sign("[enter] hit over an entry of type %i",b);
    kprintc(con,"%CNOT A SUBSET",CON_GOTO(66,19));
  }
  leave();
}

//! move one step up.
static void _parent(console *con, char k)
{
  int l=strlen(suffix);
  kdsNamer *thisnamer=currNamer;
  enter(DBMISC|DBSUB|DBNFO,"dbkn::parent");
  
  if (l>1) {
    /** we might be within an object in which case we go back to
     *  the closest namer
     */
    suffix[0]='*';
    suffix[1]=0;
  } else {
    kdsNamer *parent=currNamer->parent;
    _releaseWrapper(currNamer);
    /** note that subsets-within-objects does not have parent field
     *  but we'll resolve that with a kdsLookup(path)
     */
    currNamer=parent;
  }

  if (currNamer!=rootnamer) {
    l=strlen(path);
    while (l>0 && path[l]!='.') l--;
    path[l]=0;
  } else {
    /* since the 'enter' command blindly erase the last char ... */
    path[0]='*';
    path[1]=0;
  }
  
  if (!currNamer) {
    byte realtype=KDS_INVALID;
    unsigned pl=strlen(path);
    unsigned sl=strlen(suffix);
    
    log(KLOG_DEBUG,0,"DBKDS need to resolve %s:%s",path,suffix);
    while (pl>0 && realtype!=KDS_SET) {
      currNamer=kdsLookup(NULL,path,&realtype).set;
      log(KLOG_DEBUG,0,"%s resolved as %x(%i)",path,currNamer,realtype);
      switch(realtype) {
      case KDS_SET:
	break;
      case KDS_OBJECT:
	for(l=pl;l>0 && path[l]!='.';l--);
	if (sl==1) {
	  memcpy(suffix,path+l+1,pl-l-1);
	  sl=pl-l-1;
	} else {
	  sl-=2;
	  memcpy(suffix+sl,path+l,pl-l);
	  sl+=(pl-l);
	}
	memcpy(suffix+sl,".*",3);
	path[l]=0;
	log(KLOG_DEBUG,0,"path is now %s(%i):%s(%i)",path,pl,suffix,sl);
	sl=strlen(suffix);
	pl=strlen(path);
	break;
      default:
	currNamer=rootnamer;
	path[0]='*';
	path[1]=0;
	log(KLOG_ERROR,0,"failed to go to parent of %x(%i)",thisnamer,
	    realtype);
      }
    }
  }

  currIndex=0;
  dbKdsNaming(con);


  leave();
}

static void _refresh(console *con, char k)
{
  enter(DBMISC|DBSUB|DBNFO,"dbkn::refresh");
  currNamer=rootnamer;
  path[0]='*'; path[1]=0;
  suffix[0]='*'; suffix[1]=0;
  dbKdsNaming(con);
  leave();
}

//------------------------------------------------------------------
//  Full display and actions activation
//------------------------------------------------------------------

void dbKdsNaming(console *con)
{
  enter(DBMISC|DBSUB|DBNFO,"db::kdsNamer");
  anykey();
  printBox(con,0,2,80,22,bigBox);
  printHline(con,0,20,80,199,182,196);
  printVline(con,66,2,18,209,193,179);
  kprintc(con,"%CKDS Naming%CInfoPanel",CON_GOTO(67,3),CON_GOTO(67,4));
  dbknRefreshAll();
  kprintc(con,"%Ckds://%s",CON_GOTO(2,3),path);
  dbknNamesList(con);
  dbknRefreshCurrent(con);

  dbknSidePannel(con);
  dbknBottomPannel(con);

  sign("registering actions\n");
    nfoSetAction(MVUP_SCANCODE,_moveUp);
    nfoSetAction(MVDN_SCANCODE,_moveDn);
    nfoSetAction(ENTER_SCANCODE,_enter);
    nfoSetAction(END_SCANCODE,_refresh);
    nfoSetAction(HOME_SCANCODE,_parent);

  leave();
}  

//------------------------------------------------------------------
//    Sub-Module Initialisation
//------------------------------------------------------------------

kStatus dbknInit()
{
  enter(DBSUB,"Debug KDS Naming::init");

  rootnamer=kdsLookup(NULL,"services-var.sys.kds.root",NULL).set;

  sign("path @%x - names @%x\n",path,displayedNames);
  sign("setting initial path...\n");
  if (!path || !displayedNames)
    return intleave(FAIL);
  currNamer=rootnamer;
  path[0]='*'; path[1]=0;
  suffix[0]='*'; suffix[1]=0;
  sign("path set to \"%s\"",path);
  sign("registering info pannel...\n");
  if (!(kdsPannel=nfoRegister("kds",dbKdsNaming)))
    return intleave(FAIL);
  else {
    kprint("kds info panel now ready\n");
    sign("kds info panel now ready\n");
  }
  return intleave(path && displayedNames && suffix);
}
