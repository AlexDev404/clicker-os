/*************************************************************
 ** Complex operations on bitfields.                        **
 **---------------------------------------------------------**
 ** This is extracted from bitmem.c in order to offer the   **
 ** same service to other components if required.           **
 **---------------------------------------------------------**
 ** Initial release : pype@06.04.04                         **
 ************************************************************/
@plugin "symbols.pl"
#include <sys/global.h>
#include <koLib/bitfield.h>

symbols "kernel";

group "koLib" {

//! change a collection of bits in the array
/*! this is only appliable on arrays whose fieldwidth is 1
 *  array[sidx..eidx] will be set to value.
 */
  void export("bitsrange") 
    setRangeBits(bits array[], int s_idx, int e_idx, bits value)
    {
      dword sstart=(s_idx%dword_width);
      dword eend=(e_idx%dword_width);
      dword sidx=s_idx/dword_width;
      dword eidx=e_idx/dword_width;
      
      if (s_idx == e_idx) {
	bitSet(array,s_idx,value);
	return;
      }
      
      enter(DBMISC|DBSTORE,"bits::setrange");
      
      if (sidx == eidx) {
	/* degenerated : the whole area is on a single dword. */
	dword mask1=(0xffffffff)<<sstart;
	dword mask2=(0xffffffff)>>(dword_width - eend);
	
	sign("using mask [%x] on dword %i\n",mask1&mask2,sidx);
	if (value) array[sidx]|=(mask1&mask2);
	else array[sidx]&=(~(mask1&mask2));
	
      } else {
	dword filler=(value)?0xffffffff:0x00000000;
	
	if (sstart) {
	  dword premask=(0xffffffff)<<sstart;
	  sign("we need a premask [%x] on dword %i\n",premask,sidx);
	  if (value) array[sidx]|=premask;
	  else array[sidx]&=(~premask);
	  sidx++;
	}
	if (eend) {
	  dword postmask=(0xffffffff)>>(dword_width - eend);
	  sign("we need a postmask [%x] on dword %i\n",postmask,eidx);
	  if (value) array[eidx]|=postmask;
	  else array[eidx]&=(~postmask);
	}
	sign("filling dwords [%x .. %x[ with %x\n",sidx,eidx,filler);
	while (sidx<eidx) array[sidx++]=filler;
      }
      
      leave();
    }

  
}
