/****************************************************
 ** This is the KDS Kommunikator, that will handle **
 ** naming requests accross multiple domains.      **
 **------------------------------------------------**
 ** Initial release: not yet released              **
 ****************************************************/

#include <sys/naming.h>
#include <mem/paging.h>


tyepdef struct kommShared {
  unsigned nbpages; // how many entries in frames[]
  unsigned offset;  // where in the first frame the data begins
  unsigned size;    // how big is the data.
  mmAddr_t frames[0];
} kdsShared;

typedef enum kommRequest {
  KOMM_NOOP,
  KOMM_LOOKUP,
  KOMM_REGISTER_AT,
  KOMM_REGISTER_SH,
  KOMM_ENUMERATE,
  KOMM_RLOOKUP,
  KOMM_UPDATE_AT,
  KOMM_UPDATE_SH,
};

typedef union {
  unsigned long atomic;
  kommShared *shared;
} kommData;


//! this will create an 'exported' version of a data.
/*! If the data is already in a sharing area, we simply return
 *  its address. If not the data is first copied into the local
 *  share.
 *
 *  The 'kdsShared' structure is allocated in the kernel area.
 */
kommShared* kommExport(kdsDomain* current, void* data, int length);


//! maps an 'exported' version of a data into your remote share
/*!
 */
void* kommImport(kdsDomain* target, kommShared *shared);

//! transmit a message to a target.
/*! this call also activates the event for receiving the notification
 *  and block until the notification is received.
 */ 
kStatus kommXmit(kdsDomain *target, kommRequest msgcode, kommShared *key,
		 kommData data)
{
  enter(DBKDS|DBSYNC,"komm::xmit");

  

}
