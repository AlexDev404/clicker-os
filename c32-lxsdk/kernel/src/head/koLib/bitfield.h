/******************************************************************
 ** macros for bitfields manipulation.                           **
 **--------------------------------------------------------------**
 ** BitFields are stored in array of DWORD.                      **
 **--------------------------------------------------------------**
 ** Initial Release 25/8/00 (Pype)                               **
 ** Last Debug      -nope-                                       **
 ** Last Change     -nope-                                       **
 ******************************************************************/
#ifndef __BITFIELD_H
#define __BITFIELD_H

#define dword_width (sizeof(dword)*8)
typedef dword bits;
typedef int bidx_t;
void setRangeBits(bits array[], int sidx, int eidx, bits value);

/* number of bits used to make an array of __nbitems bitfields,
   each bitfield is __itemsize bits wide.
*/
#define bitarray(__nbitems,__itemsize) \
     (__nbitems*__itemsize)/dword_width + \
     (((__nbitems*__itemsize)%dword_width)!=0)


/* access to a bitfield as R-value */
static __inline__
bits setGetBits(bits array[],int fieldpos,int fieldwidth)
{
  return (array[fieldpos/dword_width]>>(fieldpos%dword_width)) &
    ((1<<fieldwidth)-1);
}
/* acces a bitfield as L-value */
static __inline__
void setSetBits(bits array[],int fieldpos,int fieldwidth,bits value)
{
  /* clearing position */
  int i=fieldpos/dword_width;
  int o=fieldpos%dword_width;

  array[i]&=
      ~(((1<<fieldwidth)-1) << o);
  array[i]|=
      ( (value & ( (1<<fieldwidth) -1) ) << o);
}

#ifdef __IA32__
static __inline__
bits bitGet(bits array[],int bitpos) 
{
  register byte r;
  asm volatile("bt %1,(%2); setb %0":"=r"(r):"r"(bitpos),"r"(array));
  return r;
}

static inline
void bitSet(bits array[],int bitpos,bits v)
{
  if (v)
    asm volatile("bts %0,(%1)": :"r"(bitpos),"r"(array));
  else
    asm volatile("btr %0,(%1)": :"r"(bitpos),"r"(array));
}

static inline
bits bitTestAndSet(bits array[],int bitpos)
{
  register byte r;
  asm volatile("bts %1,(%2); setb %0":"=r"(r):"r"(bitpos),"r"(array));
  return r;
}
#endif

#endif /* BITFIELD_H */
