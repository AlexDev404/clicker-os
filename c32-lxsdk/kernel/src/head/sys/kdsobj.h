/*************************************************
** Support for Objects within KDS               **
**----------------------------------------------**
** Initial release : pype @ 24.11.01            **
*************************************************/


#ifndef __KDS_OBJECTS_H
#define __KDS_OBJECTS_H

#include <sys/naming.h>

typedef void* kdsObject;
struct kdsRecognizer;

typedef char* (kdsToStringFct)(struct kdsRecognizer*, kdsObject);
typedef void (kdsSetIdFct)(struct kdsRecognizer*, kdsObject, int serial);
typedef dword (kdsLookupFct)(struct kdsRecognizer*,kdsObject, char* , byte *);

/*! The object recognizer can be bound to a struct kdsNamer and allow
 *  operations on the entries having KDS_OBJECT type flag.
 */

typedef struct kdsRecognizer {
  char *_class; //<! a symbolic name for this class
  /*! tostring() meaning is identical to Java semantic. It returns a
   *  human-readable definition of the object. It's invocated by
   *  kdsLookup("object-path$");
   */
  char *(*tostring)(struct kdsRecognizer*, kdsObject); //<! shortcut string
  /*! lookup() is used to get a specific member variable of the object.
   *  the field name must be decoded by the object recognizer itself.
   *  Invalid fields should return the appropriated KDS_INVALID in type.
   *  It's invocated through kdsLookup("object-path.field-name");
   */
  dword (*lookup)(struct kdsRecognizer*,kdsObject,
		  char* field, byte *type ); //!< accessor.
  /*! execute() is used to perform an action on an object.
   *  Invocated by kdsRegister("object-path!method-name",args);
   *  the kdsRegister function will retrieve the object pointer from its path
   *  and get a pointer to the method name.
   *  execute() is responsible for decoding that name, finding the appropriated
   *  action and performing it. The format of the arguments is not checked
   *  by KDS. It's just passed as a void pointer.
   *
   *  One special use of "execute" will be to call the object destructor
   *  (action=="x") when the object is unregistered.
   */
  int (*execute)(struct kdsRecognizer*, kdsObject,
		 char* action, void *args); //!< Not Yet Supported


  //! set up the ID field of a newly registered object.
  /*! note that the object class might refuse the object creation. In that
   *  case, the serial number is returned to the free pool and the kdsRegister
   *  call will return a failure.
   */
  kStatus (*setid)(struct kdsRecognizer*, kdsObject, int serial);
} kdsRecognizer;


//! structure for the generic recognizer framework
/*! this is an extension of kdsRecognizer structure.
 * The generic recognizer uses a KDS namespace for storing informations
 * about object structure and looks up that set at each lookup/execute command
 */
typedef struct kdsStdRecognizer {
  char *_class;
  char *(*tostring)(struct kdsRecognizer*, kdsObject); //<! shortcut string
  //! accessor.
  dword (*lookup)(struct kdsRecognizer*, kdsObject, char* field, byte *type ); 
  //! Not Yet Supported
  int (*execute)(struct kdsRecognizer*, kdsObject, char* action, void *args);
  //! set up the ID field of a newly registered object.
  void (*setid)(struct kdsRecognizer*, kdsObject, int serial);

  //! description namer.
  /*! this set will have an entry for every "visible" part of the object will
   *  have an entry in this naming space.
   *  This is a shortcut to kds://system.kds.classes.<_class>
   *  A "constant" value will be interpreted as an offset in the object where
   *  the atomic data should be extracted, a non-constant pointer will be
   *  interpreted as 
   */
  kdsNamer *descr;
} kdsStdRecognizer;

kdsStdRecognizer* kdsSetClass(char* classpath, char* targetpath,
			      kdsToStringFct* tostring,
			      kdsSetIdFct* setid);

#define kdsRecognizerInit(prefix) (kdsRecognizer){_class:#prefix, tostring:prefix##ToString, lookup:prefix##Lookup, execute:prefix##Execute, setid:prefix##SetId}

#endif
