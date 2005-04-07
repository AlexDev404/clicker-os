/********************************************************
 ** String Buffer framework                            **
 **----------------------------------------------------**
 ** A stringBuffer describes a client-allocated buffer **
 ** that can be replaced by a server-allocated buffer  **
 ** if needed.                                         **
 *******************************************************/

#ifndef __KOLIB_STRINGBUFFER_H
#define __KOLIB_STRINGBUFFER_H

typedef struct kStringBuffer {
  char *cbuffer; //!< address of the client-allocated buffer
  char *sbuffer; //!< address of the server-allocated buffer
  int max;       //!< size of the client-allocated buffer
  int used;      //!< last byte written offset
  struct kStringBuffer *prev; //!< previous StringBuffer used.
} kStringBuffer;

//! builds a new string buffer.
#define mkStringBuffer(__name, __size) \
   char __ksb##__name[__size]; \
   kStringBuffer __name={cbuffer:__ksb##__name, \
                         sbuffer: NULL,\
                         max: __size,\
                         used: 0,\
   }


//! returns the string held by the buffer.
#define sString(__sb) (((__sb)->sbuffer)?:(__sb)->cbuffer)


static __inline__ void sFlush(kStringBuffer *sb) {
  sb->used=0;
}

//! appends a string at the end of the buffer.
static __inline__ void sAppend(kStringBuffer *sb, char *str) {
  char *buf;
  int u=sb->used, m=sb->max; 
  for (buf=sb->cbuffer+u; *str && u<m;u++,buf++,str++) *buf=*str;
  sb->used=u;
}

//! force the given sb to be used as system-glocal string buffer.
static __inline__ void sDefine(kStringBuffer *sb) {
  struct sysGlocals *sg=getSysGlocals();
  sb->prev=sg->kdsToString;
  sg->kdsToString=sb;
}

//! reverts to the previous system-glocal string buffer
static __inline__ void sDismiss() {
  struct sysGlocals *sg=getSysGlocals();
  kStringBuffer *sb=sg->kdsToString;
  if (sb) sg->kdsToString=sb->prev;
}

//! appends the content of the current system-global string buffer into the former one.
static __inline__ void sMergeDown() {
  struct sysGlocals *sg=getSysGlocals();
  kStringBuffer *sb=sg->kdsToString, *prev;
  
  prev=sb->prev;
  if (prev) sAppend(prev,sString(sb));
}

static __inline__ void sSetup() {
  getSysGlocals()->kdsToString=NULL;
}

static __inline__ kStringBuffer* sCurrent() {
  return getSysGlocals()->kdsToString;
}

//! tells the place where additionnal data can be written
#define sHere(sb) (sb->cbuffer+sb->used)

//! tells how much space you still have in your SB.
#define sLen(sb) (sb->max - sb->used)

#endif
