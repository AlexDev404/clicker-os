/* -- slang -- */

#include <api/kernel.api>
#include <sys/global.h>

#include <slang.h>

#include <sys/io.h>
#include <pci.h>

#define DONE SUCCESS+1

kStatus pci_scan(pciState *state, unsigned *vendor, unsigned *dev, unsigned *_class, unsigned *sub)
{
	unsigned long vdev = 0 ;
	byte c;

	while(1){
 		state->dev_fn++;
    		if(state->dev_fn >= 256) {
      			state->dev_fn = 0;
      			state->bus++;
      			if(state->bus >= 8)
				return DONE;
    		}

		if((state->dev_fn & 0x07) == 0) {
      			if(!pciReadCfgByte(state, PCICFG_HEADERTYPE, &state->hdr_type)){
				return FAIL;
			}
    		}// not a multi-function device
    		else if((state->hdr_type & 0x80) == 0){
      			continue;
		}

    		/* 00=PCI_VENDOR_ID */
    		if(!pciReadCfgDword(state, PCICFG_VENDORID, &vdev)){
      			return FAIL;
		}

		/* some broken boards return 0 if a slot is empty: */
    		if(vdev == 0xFFFFFFFFL || vdev == 0){
      			state->hdr_type = 0;
    		}else{
      			break;
		}
	}

  	*vendor = (unsigned)vdev & 0xFFFF;
  	vdev >>= 16;
  	*dev = (unsigned)vdev;
	if(!pciReadCfgByte(state, PCICFG_CLASS+1, &c)) return FAIL;
  	*sub = c;
  	if(!pciReadCfgByte(state, PCICFG_CLASS+1, &c) != 0) return FAIL;
  	*_class = c;

	kprint("pci%2x-%2x class%2x.%2x\n", state->bus, state->dev_fn, *_class, *sub) ;

  	return 0;
}
