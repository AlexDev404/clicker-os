/* -- slang -- */
/************************************************************************
 ** Displays a Info Shower control pannel for DEbug System             **
 **                                                                    **
 **--------------------------------------------------------------------**
 ** Shows the list of known DEBUG CLASSES and the current CALLS STACK  **
 ** [PGUP] & [PGDN] : moves within CLASSES list                        **
 ** [ENTER] :         changes the class visibility in trace            **
 ** [+] & [-] :       change the trace max. depth                      **
 **--------------------------------------------------------------------**
 ** TODO : uniform cursor movement (arrows instead of PGUP/PGDN)       **
 **--------------------------------------------------------------------**
 ** Initial Release : pype - feb 2001                                  **
 ** Last Debug      : pype - 5.3.1 - stack highlight corrected         **
 ** Last Change     : pype -16.4.1 - Became a module                   **
 ************************************************************************/
//#define __MODULE_HELPER__
#include <api/kernel.api>
#include <sys/global.h>
#include <api/shower.h>
#include <sys/kvars.h>
#include <sys/showinfo.h>
#include <sys/display.h>
#include <sys/svcstruc.h>
//#include <usemod.h>
#include <slang.h>

int logLevel;
extern int skiplevel;

#define DbTop getSysGlocals()->_DbTop
/*
//extern dspBoxPattern *pSmallBox,*pBigBox;
symbols group("ksyms.debug")
//import("top")   int *DbTop;
import("level") int *DbLvl;
import("mask")  int *DbMsk;
import("stack") int *DbStk;
import("names") void **_DbNam;
import("pid") int *DbPid;
end
end
#define DbNam ((char**)(_DbNam))
*/

//! symbolic print names for debug classes
char * debugClasses[DEBUG_NBCLASSES]={
  "DBINIT","DBSUB","DBFILE","DBMISC",
  "DBINT","DBMEM","DBKDS","DBSTORE",
  "DBPROC","DBNFO","DBPAGE","DBSCALL",
  "DBSYNC","DBALLOC","DBEVENT","DBIO"
};

char * logClasses[]={
  "PANIC   ",
  "SEVERE  ",
  "SECURITY",
  "ERROR   ",
  "WARNING ",
  "LOG     ",
  "DEBUG   ",
};

int selected=0;
void dbDebug(console *con);

//==================================================
// display sub-routines
//==================================================

//! Displays classes visibility
void dbSidePannel(console *con) {
  int i;
  for (i=0;i<DEBUG_NBCLASSES;i++) {
    if (i==selected) 
      kprintc(con,"%C%C%s%C",CON_GOTO(67,5+i),CON_COLOR(WHITE,BLACK),
	      debugClasses[i],CON_COLOR(LGREY,BLACK));
    else kprintc(con,"%C%s",CON_GOTO(67,5+i),debugClasses[i]);
    kprintc(con,"%C%s",CON_GOTO(75,5+i),(DbMsk & (1<<i))?" ON":"OFF");
  }
}

//! displays the current stack
void dbStack(console *con)
{
  int i;
  kprintc(con,"%C names @ %x[0]=%x",CON_GOTO(3,22),DbNam,DbNam[0]);
  for (i=0;i<20;i++)
    if (i<DbTop)
      kprintc(con,"%C%C%s (%4x)",CON_GOTO(3,4+i),
	      ((DbStk[i] & DbMsk)==DbStk[i])?CON_COLOR(LGREY,BLACK):
	      CON_COLOR(GREY,BLACK),
	      DbNam[i],DbStk[i]);
  kprintc(con,"%C",CON_COLOR(LGREY,BLACK));
}

//=======================================================
//   Action for keyboard events
//=======================================================


//! [HOME] : refresh display and let the debugger continuing the program.
static void _refresh(console *con, char k)
{
  enter(DBMISC|DBSUB|DBNFO,"dbkn::refresh");
  dbDebug(con);
  skiplevel=-1;
  leave();
}

//! [PGDN]: move down in classes list
static void _moveDn(console *con, char k)
{
  enter(DBMISC|DBSUB|DBNFO,"db::movedn");
  if (selected<DEBUG_NBCLASSES-1) selected++;
  dbSidePannel(con);
  leave();
}

//! [PGUP]: moves up in classes list
static void _moveUp(console *con, char k)
{
  enter(DBMISC|DBSUB|DBNFO,"db::moveup");
  if (selected>0) selected--;
  dbSidePannel(con);
  leave();
}

//! [ENTER] toggles visibility state
static void _change(console *con, char k)
{
  int i;
  enter(DBMISC|DBSUB|DBNFO,"db::change");
  skiplevel=0;
  i=1<<selected;
  DbMsk^=i;
  dbSidePannel(con);
  leave();
}

//! [+] increase depth
static void _levelUp(console *con, char k)
{
  enter(DBMISC|DBSUB|DBNFO,"db::lvlup");
  if (DbLvl<DEBUGMAXDEPTH-1) (DbLvl)++;
  kprintc(con,"%CCurrent Level:%2x -- Maximum Level:%2x -- log : %s",
	  CON_GOTO(2,3), DbTop, DbLvl, logClasses[logLevel] );
  leave();
}

//! [-] decrease depth
static void _levelDn(console *con, char k)
{
  enter(DBMISC|DBSUB|DBNFO,"db::lvldn");
  if (DbLvl>1) (DbLvl)--;
  kprintc(con,"%CCurrent Level:%2x -- Maximum Level:%2x -- log : %s",
	  CON_GOTO(2,3), DbTop, DbLvl, logClasses[logLevel] );
  leave();
}

//! [<-] less loggin
static void _lesslog(console *con,char k)
{
  logLogMsg m;
  enter(DBMISC|DBSUB|DBNFO,"db::lesslog");

  if (logLevel>0) logLevel--;
  m.lvl=logLevel;
  kdsSend((kdsService*)_kds("services.sys.error").ptr,"log:setLevel",&m);
  kprintc(con,"%CCurrent Level:%2x -- Maximum Level:%2x -- log : %s",
	  CON_GOTO(2,3), DbTop, DbLvl, logClasses[logLevel] );
  leave();
}

//! [->] more loggin
static void _morelog(console *con,char k)
{
  logLogMsg m;
  enter(DBMISC|DBSUB|DBNFO,"db::morelog");

  if (logLevel<KLOG_DEBUG) logLevel++;
  m.lvl=logLevel;
  kdsSend((kdsService*)_kds("services.sys.error").ptr,"log:setLevel",&m);
  kprintc(con,"%CCurrent Level:%2x -- Maximum Level:%2x -- log : %s",
	  CON_GOTO(2,3), DbTop, DbLvl, logClasses[logLevel] );
  leave();
}

//========================================================
//! Global displayer
//========================================================
void dbDebug(console *con)
{
  logLogMsg m;

  enter(DBMISC|DBSUB|DBNFO,"db::debug");
  anykey();
  printbox(con,0,2,80,22,bigBox);
  printhline(con,0,20,80,199,182,196);
  printvline(con,66,2,18,209,193,179);
  kprintc(con,"%CDebug     %CInfoPanel",CON_GOTO(67,3),CON_GOTO(67,4));
  kdsSend((kdsService*)_kds("services.sys.error").ptr,"log:getLevel",&m);
  logLevel=m.lvl;

  kprintc(con,"%CCurrent Level:%2x -- Maximum Level:%2x -- log : %s",
	  CON_GOTO(2,3), DbTop, DbLvl,
	  logClasses[logLevel]
	  );

  dbSidePannel(con);
  dbStack(con);
  sign("registering actions\n");
    nfoSetAction(MVUP_SCANCODE,_moveUp);
    nfoSetAction(MVDN_SCANCODE,_moveDn);
    nfoSetAction(ENTER_SCANCODE,_change);
    nfoSetAction(HOME_SCANCODE,_refresh);
    nfoSetAction(PLUS_SCANCODE,_levelUp);
    nfoSetAction(MINUS_SCANCODE,_levelDn);
    nfoSetAction(MVLF_SCANCODE,_lesslog);
    nfoSetAction(MVRG_SCANCODE,_morelog);
  leave();
}  

int dbPannel;

//------------------------------------------------------------------
//    Sub-module initialisation
//------------------------------------------------------------------
kStatus dbDebugInit()
{
  enter(DBINIT|DBSUB,"DebugPannel::Init");
  if (!(dbPannel=nfoRegister("debug",dbDebug)))
    return intleave(FAIL);
  else {
    kprint("Debug Control panel now ready\n");
    sign("Debug Control panel now ready\n");
    anykey();
  }
  return intleave(SUCCESS);
}


