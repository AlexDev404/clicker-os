/***************************************************************************
 ** Kernel Dynamix System                                                 **
 ** Services system (objects networ)                                      **
 **-----------------------------------------------------------------------**
 ** Initial release: pype - 03.12.00                                      **
 ** Last Change:     pype - 08.12.00 : "Refresh Needed" flag in Clients.  **
 **                         10.12.00 : "wakeup" & "sleep" in servers.     **
 ** Pype - 10.07.01 : asynchronous resources registering in kdsModule     **
 ** Pype - 19.05.03 : multiple server instance support                    **
 ** Pype - 09.06.03 : give policy.send & policy.select the interface      **
 **   rather than the implementation list.                                **
 ***************************************************************************/


#ifndef __KDS_H
#define __KDS_H

/** features **/
#define __VIRTUAL_SETS__
#define __MOD_DEPENDENCIES__
#define __KDS_SERVER_INSTANCE__
/** endfeatures **/

#include <koLib/rwshare.h>
#include <koLib/sets.h>
#include <sys/naming.h>
#include <koLib/list.h>

#ifdef __INSIDE_KDS__
extern vset_class kdsDefaultClass;
int kdsCompareKeys(kdsBinding *k1, kdsBinding *k2);
int kdsNextSize(int currsize);
#endif

/*******************************************************************
 *** Structures names declarations                               ***
 *******************************************************************/
typedef struct kdsImplement kdsImplement;
typedef struct kdsInterface kdsInterface;
typedef struct kdsService kdsService;
typedef struct kdsServer kdsServer;
typedef struct kdsPolicy kdsPolicy;
typedef struct kdsMethod kdsMethod;
typedef struct kdsClient kdsClient;
typedef struct kdsModule kdsModule;
typedef struct kdsMessage kdsMessage;

//-----------------------------------------------------------------------
//! "method" type in KDS
/*! \param sdata: pointer to the private structure of the called server
 *  \param msg: pointer to the transmitted message
 *  The message structure is supposed to be known from both client & server
 *///--------------------------------------------------------------------
typedef int (kdsProcPtr)(void *sdata,void *msg);
typedef void (kdsActivityCallback)(kdsImplement*,...);

//! defines actions that may be used on a shared object
typedef enum kdsShare{
  KDSS_NONE,      //!< no sharing required
  KDSS_GETREAD,   //!< get read acces
  KDSS_RELEASEREAD, //!< release read access
  KDSS_GETWRITE,  //!< get write access
  KDSS_RELEASEWRITE //!< release write access
} kdsShare;

#include <sys/kdsdef.h>


/**************************************************************************
 ** Structures for services system
 **************************************************************************/

//! informations representing an "object network"
struct kdsService { 
  char *name;            //!< service name
  struct kdsDomain *dom;        //!< the domain this service belongs to.
  vset_object interfaces;//!< interfaces for this service
  koList *servers;       //!< list of registered servers
  kdsPolicy *policy;     //!< messages management policy
};

//! server description
struct kdsServer {
  char *name;            //!< unique printname 
  kdsModule *from;       //!< module owning that server
  kdsService *svc;       //!< services that holds this server
  kStatus (*open)();     //!< initialisation function
  kStatus (*close)();    //!< uninitialisation function
  kStatus (*respawn)();  //!< recovery function for severe errors
  kdsActivityCallback *sleep;  //!< server activity management
  /*!< This function can be used to inform the server that one of
   *   its implementations has been "shadowed" by the network policer
   */
  kdsActivityCallback *wakeup; //!< server activity management 
  /*!< This function can be called by the network policer to inform
   *   the server that a shadowed implementation is back usable.
   */
  koList *implements;    //!< implementations list
};

//! states for a service interface
typedef enum kdsIstatus {
  KDS_IEMPTY,    //!< no method (empty, just after building)
  KDS_IBUILDING, //!< under construction
  KDS_IREADY,    //!< ready to be used
  KDS_IMANAGE    //!< currently under modification, do not use right now
} kdsIstatus;

//! service interface
struct kdsInterface {
  kRWshare sharer;        //!< interface acces control
  kdsIstatus stat;        //!< state
  byte nbmethods;         //!< number of methods
  kdsService *svc;        //!< service owning that interface
  kdsInterface *extends;  //!< base interface (if extension is used)
  vset_object methods;    //!< methods name-to-id mapper
  koList *implist;        //!< available implementations
  char *pname;            //!< for debug purpose, interface name.
};


//!  policy used to choose the receiver of a "kdsSEnd" message
/*! \param ilist: the 'set of implementations' in which the policy choose
 *  \param msg: the message to be transmitted (for multi-send)
 *  \param nb:  the method number to be called (for multi-send)
 *  \param tgt: where should we store server's private info ?
 */

/*! \param next: used for iteration. If the call returns a non-null value in
 *  next, then it should be called back for additionnal implmentations.
 *  a null next value as input means we want to start the list.
 */
typedef kdsImplement* (kdspSendMsgFct)(kdsInterface *itf, void *msg, void** tgt, void **next);

//!  policy used for implementation add
typedef koList* (kdspInsertFct)(koList *ilist, kdsImplement *item);
//!  policy used when implementation removed.
typedef koList* (kdspRemoveFct)(koList *ilist, kdsImplement *item);
//!  policy used to gives a new client an interface
/*!  note that we might want the client pointer in order to 
 *   apply special policies like device selection, etc.
 */
typedef kdsImplement* (kdspSelectFct)(kdsInterface *itf, kdsClient *client);

//! network policy
struct kdsPolicy {
  kdspSendMsgFct *send; //!< elects a target-implementation for a single message.
  kdspInsertFct *insert;//!< insert a new implementation.
  kdspRemoveFct *remove;//!< removes an implementation
  kdspSelectFct *select;//!< peeks an implementation for a new client
};

//! record describing a method in an interface
struct kdsMethod {       
  unsigned int no:8;    //!< method assigned number
  unsigned int hash:24; //!< hashed name
  char *name;           //!< complete name
};

//! wakeup prototype for the "update" policy.
/*! if no provider was present before the current one, old is NULL.
 *  if the server needs a method from the previous implementation
 *  that is not present in the provided "old" implementation, then
 *  it will have report this through the init() function of the module
 *  or through the "open()" method for the server.
 *
 *  it will also have to notify the policy by returning FAIL, so that
 *  the current 'top policy' isn't changed.
 */
typedef kStatus (kdsUpdateWakeup)(kdsImplement *me, kdsImplement *old);

//! argument to the kdsMaintainState functions, telling what to do.
enum kdsStatusOperation {
  KDSSOP_INITIALIZE, //!< define the 'setstate' function :)
  KDSSOP_CREATE, //!< attach new state to the 'client' function
  KDSSOP_DELETE, //!< 
  KDSSOP_EXPORT, //!< for future use
  KDSSOP_IMPORT, //!< for future use
};


//! manage client-based state
/*! this function is intentionnally made compatible with kdsActivityCallback
 *  so that if wished, one can use 'on open' as the maintain state.
 */
typedef void (kdsMaintainState)(kdsImplement *imp,
				kdsClient* c, enum kdsStatusOperation op);

//! interface implementation
struct kdsImplement {
  kdsServer *srvr;        //!< server that provides this implementation
  kdsInterface *itf;        //!< implemented interface.
  kdsClient *clients;       //!< registered clients list
  kdsMaintainState *setstate; //!< function used to create/remove "selected instance".
  struct kQueue *messages;  //!< wait queue (for asynchronous servers)
  /* \feature: AsynchronousServers */
  kdsProcPtr *methods[AUTOSIZE];   //!< methods table
  /*!< The entry 0 of the implementation's method table holds a pointer 
   *   to the private datas of the server and defines the "server state".
   */
};

#define KDS_DEFER_LINK ((void*) 0xffffffff)
#define KDS_LOCAL_LINK ((void*)0x5e1f5e1f)

//! client structure states
typedef enum kdsClientStatus {
  KDSC_BUILDING,    //!< the client has not yet registered
  KDSC_OK,          //!< the client is ready
  KDSC_UPDATE,      //!< the client should update its infos
  /*!< this state is set by the policer when the client's current 
   *   implementation is made unavailable (for instance, due to server
   *   removed) or simply changed by a new server incoming.
   */
  KDSC_SELF,        //!< special flag telling the server is in this module.
  KDSC_DEFERRED,   //!< the link is deferred until the client sets prefs.
  /*!< this state is set by the "clientRefresh" function which receives
   *   a special KDS_DEFER_LINK result from a policy.select()
   *   if we were attempting to invoke the client, it's an error condition,
   *   but not if we were just building it :
   */
} kdsClientStatus;


//--------------------------------------------------------------------
//! registered client structure
/*! Clients are grouped in a linked list starting at their implementation.
 *  Each has a link to its implementation and interface
 *  TODO : replace the "name table" by a "offset table", telling for
 *  each client function which server function must be used, so that
 *  we avoid the cost of repeating and comparing strings...
 *///-----------------------------------------------------------------
struct kdsClient {
  void *preferences; //!< key for server selection by the policy.
  void *selected;    //!< the instance selected for the client (if any)
  kdsClient *next;   //!< next client in same implementation
  kdsClientStatus stat; //!< client state
  kdsImplement *imp; //!< implementation used by the client
  kdsInterface *itf; //!< related interface
  char **names;      //!< names table, used to regenerate pointers table.
  /*!< Ends with a "NULL" pointer */
  kdsProcPtr **methods; //!< pointer to the methods pointers table.
};

/**************************************************************************
 ** Messages, etc.                                                       **
 **************************************************************************/

//! error codes
typedef enum kdsError {
  KDSE_OK,           //!< (0) no error
  KDSE_METHODSCOUNT=48, //!< 48) the interface doesnt implement every fct
  KDSE_BADMETHOD,    //!< 49) one method is not present
  KDSE_BUILD,        //!< 50) unable to build a new interface
  KDSE_SYNTAX,       //!< 51) path syntax invalid
  KDSE_NOENT,        //!< 52) request for an inexistant object (interface;)
  KDSE_NOMETHOD,     //!< 53) invalid method name
  KDSE_REJECTED,     //!< 54) processing rejected, message error
  KDSE_NOTREADY,     //!< 55) attempt to use a non-ready client
  KDSE_NOSERVER,     //!< 56) no more server for a given client
  KDSE_ACCESS,       //!< 57) access denied.
  KDSE_NOPATH,       //!< 58) invalid path
  KDSE_SYMDUP,       //!< 59) symbol redefinition
  KDSE_CONST,        //!< 60) attempt to modify a constant binding
  KDSE_NOIMP,        //!< 61) no implementation available.
  KDSE_BADTYPE,      //!< 62) trying to do an operation that this 'object' doesn't support.
} kdsError;

struct kdsExchange{}; //pour plus tard, quand le message devra traverser
// diffeBrents espaces d'adressage.

struct kdsMessage {
  byte len;  //!< message length
  struct kdsExchange from; //!< sender information (where to copy answers)
  byte data[AUTOSIZE];     //!< message body
};

//! loadable module descriptor
/*! Each module structure is registered under system.modules.* and
 *  in an internal AVL tree that can be used for quick retrieval of
 *  a module from the address of a symbol it has exported.
 */
struct kdsModule {
  char *name;         //!< module name (must be unique)
  void *base;         //!< memory used by the module
  int size;
  short int level;    //!< runlevel when module came in
  byte type;          //!< module type (kernel, system, user-level ...)
  kStatus (*reset)(); //!< halting function
  koList *clients;    //!< clients identifiers list
  koList *servers;    //!< servers provided
  /* \beginfeature ModDependencies */ 
  koList *undo;      //!< the 'undo list' created while loading.
  koList *depends;    //!< list of kdsModule this module depends on
  int refcount;       //!< amount of modules that depends on this one.
  char *filename;     //!< used to get exports list on unload to remove entries
  /* \endfeature ModDependencies */
  /* \beginfeature AsynchronousServer */
  koList *threads;    //!< threads built for server management
  koList *queues;     //!< message queues built
  /* \endfeature */
};

/**************************************************************************
 ** Functions declaration
 **************************************************************************/
#ifndef __MODULE__
// "class kds::Interface" methods
kdsInterface* kdsInterfaceCtor (int nbMethods, kdsInterface *extends);
void          kdsInterfaceDtor (kdsInterface *me);
int           kdsGetMethod     (kdsInterface *itf, char *method);
int           kdsAddMethod     (kdsInterface *itf, char *method);
kStatus       kdsAddImplement  (kdsInterface *itf,kdsImplement *imp);
kStatus       kdsDelImplement  (kdsInterface *itf, kdsImplement *imp);


// "class kds::implement" methods
kdsImplement *kdsImplementCtor(kdsInterface *itf,int nb, kdefMethod mth[]);
void          kdsImplementDtor(kdsImplement *me);
void          kdsRegisterClient(kdsImplement *me, kdsClient *client);
void          kdsUnregisterClient(kdsClient *me);

// "class kds::client" methods
kdsClient* kdsClientCtor(struct kdsDomain*,kdsInterface *itf, char *names[], 
			 kdsProcPtr *ptr[]);
void       kdsClientDtor(struct kdsDomain*,kdsClient *me);
kdsError   kdsInvoque   (kdsClient *me, int no, void *m);
kStatus kdsClientRefresh(kdsClient *me);
kdsError   kdsLock      (kdsClient *me);
void       kdsUnlock    (kdsClient *me);

// "class kds::server" methods
kdsServer* kdsServerCtor(struct kdsDomain*,char *name, kdsModule *from, 
			 kStatus(*open)(),kStatus(*close)(),
			 kStatus(*respawn)(),
			 kdsActivityCallback *wk,kdsActivityCallback *slp);
void       kdsServerDtor(struct kdsDomain*,kdsServer *me);
void   kdsServerProvides(kdsServer* svr, kdsImplement *imp);

// "class kds::service" methods
kdsService*        kdsSvcCtor(char *path, kdsPolicy *p) ;
kStatus       kdsAddInterface(kdsService *svc, char *name, kdsInterface *itf);
kdsInterface* kdsGetInterface(kdsService *svc, char *name, kdsShare mode);
kStatus          kdsAddServer(kdsService *svc, kdsServer *me, 
			      kdefImplement implementations[],
			      struct kQueue *msgqueue);
void          kdsRemoveServer(kdsService* me, char* server);
kdsError      kdsSend        (kdsService *svc, char *code, void *msg);
kdsClient*    kdsAddClient   (kdsService *svc,char *interface,char **names,
			      kdsProcPtr **tbl);
kdsClient*    kdsLazyClient  (kdsService *svc,char *interface, char **names,
			      kdsProcPtr **tbl);
#endif
#define _kds(x) kdsLookup(NULL,x,NULL)
#define _kds_(x,y) kdsLookup(_kds(x).set,y,NULL)



#endif  /* KDS.H */
