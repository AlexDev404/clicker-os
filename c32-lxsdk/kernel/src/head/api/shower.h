#ifndef __API_SHOWER_H
#define __API_SHOWER_H

// use display interface : client("display","box") boxClient
// use box     interface : client("sys.showinfo","basic") nfoClient

#include <sys/display.h>
#include <sys/showinfo.h>
#include <sys/kds.h>

#error "obsolete interface. Please use <api/display.api> instead"

//! info system - register action (k,action)
typedef struct nfoActionMsg {
  char key;
  void (*action)(console *con,char k);
} nfoActionMsg;

//! info system - register pannel (name,print) -> no
typedef struct nfoRegisterMsg {
  char *name;
  void (*print)(console*);
  int nb;
} nfoRegisterMsg;

//! for printbox
typedef struct dspPrintBoxMsg {
  console* con; //!< console identifier
  char x,y,w,h; //!< box coordinates
  dspBoxPattern pattern; //!< drawing pattern.
} dspPrintBoxMsg;

//! for printarea(con, area)
typedef struct dspAreaMsg {
  console* con;
  dspArea area;
} dspAreaMsg;

//! for printvline & printhline
typedef struct dspHlineMsg {
  console* con;
  char x,y,len,stx,etx,txt;
} dspHlineMsg;

typedef struct dspPrintMsg {
  console* con;
  char txt[0];
} dspPrintMsg;

extern kdsClient *boxClient;
enum box_methods {BOX_PRINT=1,BOX_BOX,BOX_AREA,BOX_HLINE,BOX_VLINE};

extern dspBoxPattern *pSmallBox;
extern dspBoxPattern *pBigBox;

static __inline__ void printbox(console *con,char x,char y,char w,char h,
			   dspBoxPattern pattern)
{ dspPrintBoxMsg m={con,x,y,w,h,pattern};
  kdsInvoque(boxClient,BOX_BOX,&m);
}
static __inline__ void printarea(console *con,dspArea area)
{ dspAreaMsg m={con,area};
  kdsInvoque(boxClient,BOX_AREA,&m);
}

static __inline__ void printhline(console *con, char x,char y,char len,char stx,
			     char etx,char txt) 
{ dspHlineMsg m={con,x,y,len,stx,etx,txt};
  kdsInvoque(boxClient,BOX_HLINE,&m);
}

static __inline__ void printvline(console *con, char x,char y,char len,char stx,
			     char etx,char txt) 
{ dspHlineMsg m={con,x,y,len,stx,etx,txt};
  kdsInvoque(boxClient,BOX_VLINE,&m);
}
extern kdsClient *nfoClient;
enum nfo_methods {NFO_REGISTER=1,NFO_ACTION,NFO_UNREGISTER,NFO_TEST};

static __inline__ kStatus nfoRegister(char *name, void(*print)(console*))
{ 
  nfoRegisterMsg m={name,print};
  kdsInvoque(nfoClient,NFO_REGISTER,&m);
  return m.nb;
}

static __inline__ void nfoSetAction(char k, void(*action)(console *con,char k))
{
  nfoActionMsg m={k,action};
  kdsInvoque(nfoClient,NFO_ACTION,&m);
}

static __inline__ void nfoUnregister(char *name, int no)
{ 
  nfoRegisterMsg m={name,NULL,no};
  kdsInvoque(nfoClient,NFO_UNREGISTER,&m);
}

static __inline__ kStatus nfoTest(int no)
{ 
  nfoRegisterMsg m={nb:no};
  kdsInvoque(nfoClient,NFO_TEST,&m);
  return m.nb;
}



#endif
