/**************************************************************************/
/*! \file
 ** \brief Structures describing modules, servers, etc. to be installed.
 ** Those structures are used to build KMOD files. Once they've been processed
 ** by the module loader, they'll turn into their kdsXyz counterpart.
 ** \sa kds.h modules.c modload.c
 **************************************************************************/

#ifndef __KDSDEF_H
#define __KDSDEF_H

#include <file/kmod.h>

#ifndef __KDS_H
/* we could be called from a tool that needs access to kmod structures :) */

/*******************************************************************
 *** Structures names declarations                               ***
 *******************************************************************/
typedef void kdsImplement;
typedef void kdsInterface;
typedef void kdsService;
typedef void kdsServer;
typedef void kdsPolicy;
typedef void kdsMethod;
typedef void kdsClient;
typedef void kdsModule;
typedef void kdsMessage;
typedef void (kdsActivityCallback)(kdsImplement *,...);
typedef void (kdsProcPtr)(void* server, void* msg);
#endif

//! for SLANG compatibility
typedef kdsActivityCallback kdefActivity;

//! describe a method for a server
/*! Methods are grouped together in a table to make the kdefImplement ation
 *  the server provides. 
 */
typedef struct kdefMethod {
  union {
    char *name;  //!< symbolic name of the method
    byte no;     //!< identification number of this method
  } id; //!< how do we identificate the method.
  /*!< initially, we use the "name" field (which refers to a string in the
   *   KMOD file, then turn it into a method identification by looking up
   *   the target kdsInterface struct.
   */
  kdsProcPtr *proc; //!< pointer to the function implementing the method.
} kdefMethod;

//! description of an implementation 
/*! will be converted into a kdsImplement by kdsImplementCtor() and
 * kdsAddServer().
 */
typedef struct kdefImplement {
  union {
    char *name;         //!< symbolic name of the target interface
    kdsInterface *ptr;  //!< the effective target interface (once decoded)
  } interface;  //!< defines the interface to be implemented.
  /*! The interface is identified by its symbolic name (within a service) 
   *  within the KMOD file. At loading, this information is replace by a 
   *  pointer to the effective interface structure. */
  int nbmethods; //!< how much methods are available
  /*!< this amount must reflect the number of methods of the interface's 
   *   description if we want a successful loading.
   */
  kdefMethod methods[AUTOSIZE]; //!< methods table.
  /*!< the table should have one entry for each method of the interface
   *   description, and names must match.
   */
} kdefImplement;


typedef kStatus (kdefInit)();

//!< Informations needed to add a new server
/*! This structure has all the datas you need to call kdsServerCtor() and
 *  kdsAddServer() in order to add a server on a given service.
 */
typedef struct kdefServer {
  union {
    char *name;         //!< server name - should be unique.
    kdsServer *ptr;
  } id;                 //!< server identification 
  union {
    char *name;
    kdsService *ptr;
  } service;            //!< target service identification
  void *_private;        //!< private datas
  kStatus(*open)(); /*!< this method will be called to start the server on 
		      it's way. */
  kStatus(*close)(); /*!< this method will be called to stop the server before
		      *   the module where it comes from gets removed */
  kStatus(*respawn)(); /*!< not yet used. */
  kdsActivityCallback *wk;  /*!< */
  kdsActivityCallback *slp; /*!< */
  kdefImplement *imps; //!< array of implementations
  /*!< this array must be ended by an "empty" implementation - this is a
   *   kdefImplement which symbolic name is NULL and that has no methods.
   */
#ifndef __NO_ASYNC_SERVERS__
  char *queue_name; //!< name of a message-queue template
  /*!< this template is a function registered into system.templates.queue.*
   *   that will be used to store messages for this server if this is an
   *   asynchronous server
   */
  struct kQueue **queue_target; //!< tells where to store new queue's address 
  char *thread_name; //!< name of a thread template
  /*!< this template is a function registered into system.template.thread.*
   *   and is used to start a new thread that will receive messages everytime
   *   a method must be run.
   *  \sa kdsAsyncServerLoop()
   */
  struct kThread **thread_target;
#endif
} kdefServer;

  //! definition of an interface to be built.
  /*! this structure will be converted into a kdsInterface by
   *  modCheckInterfaces().
   */
typedef struct kdefInterface {
  char *name; //!< symbolic name of this interface (in the service)
  char *extends; //!< symbolic name of the interface it extends (if any)
  char* methods[AUTOSIZE]; //!< symbolic name of the methods to implement
} kdefInterface;

  //! definition of a service to be built.
  /*! it will be turned into a kdsService and registered by modServiceLoad()
   */
typedef struct kdefService {
  char *name; //!< path of the new service (without the "services." prefix)
  char *policy; //!< symbolic name of the service policy to be used.
  /*!< this name is resolved into a kdsPolicy structure by looking into
   *   "system.policy.*"
   */
  int nbitf; //!< how much interfaces are defined with the service.
  /*!< note that more interfaces can be defined later and added to 
   *   the service.
   */
  kdefInterface interfaces[AUTOSIZE]; //!< the interfaces themselves.
} kdefService;

  //!< type of entries in the symbol import/export table of the KMOD file.
typedef enum kdefSymbolType {
  KDSX_END,     //!< end of description
  KDSX_SYMBOL,  //!< symbol exportation
  KDSX_GROUP,   //!< starts a group (set) of symbols
  KDSX_ENDGROUP,//!< ends the current group.
  /*!< we will then continue with the last interrupted group. */
  KDSX_IMPORT,  //!< imports a symbol.
  KDSX_SYMPORT, //!< abort-loading-on-fail importation of a symbol.
  /*!< this is usually reserved for automatically-generated dependencies.
   */
  KDSX_COMMANDMASK=7, //!< identifies the type of operation (see above)
  KDSX_TYPEMASK=3840, //!< bits 8-11 code the kdsExportType of the symbol.
} kdefSymbolType;

  //! decodes the type of a kdefSymbolType.
#define kdsExportType(defsym) (((defsym)>>8)&KDS_TYPEMASK)?(((defsym)>>8)&KDS_TYPEMASK):(KDS_ATOMIC|KDSA_POINTER)

  //! entry of the import/export symbol table of the module.
typedef struct kdefSyms{
  kdefSymbolType type; //!< what kind of command is this
  char *name; //!< symbolic name of the symbol/group. (unused with END command)
  void *value; //!< value to be exported / target address for import
} kdefSyms;


//! Client Description
  /*! request to get a service */
typedef struct kdefClient{
  char *service; //!< identifies the service we'd like to receive.
  char *interface; //!< what interface are we interrested in ?
  kdsClient **target; //!< where should we store the result ?
  char *names[AUTOSIZE]; //!< NULL-terminated list of the requested methods.
  /*!< if names is NULL, then the whole interface is used by the client
   *  and the method order is the one of interface definition (this is
   *  mainly used for WELL_KNOWN interfaces).
   */
} kdefClient;

#define MOD_LINK_MAGIC "LINK"
/*#define MOD_INIT_MAGIC "_init"
  #define MOD_RESET_MAGIC "_reset"
*/
//! description of the whole module. 
/*! This is the structure you'll find at entry point of a KMOD file.
 */
typedef struct kdefModule {
  char magic[4]; //!< 'LINK' magic number
  kdefService *svc; 
  kdefSyms *syms;
  kdefServer *srv;
  kdefClient *clients;
  kStatus (*init)(); //!< module initialization.
  kStatus (*reset)(); //!< module termination.
  kdefSyms *autosyms; //!< list of automated-imports (KMOD v2.0)
} kdefModule;


//! describe the context of invocation for modExportSymbols.
typedef enum kdefLoadingStage {
  KMOD_STAGE_BOOT, //!< modExportSymbols used by microkernel at boot time
  KMOD_STAGE_NORMAL, //!< modExportSymbols used for legacy module im/export
  KMOD_STAGE_AUTO, //!< modExportSymbols used for automatic symbol imports.
  KMOD_STAGE_UNLOAD, //!< modExportSymbols used for removing symbol exported.
} kdefLoadingStage;

struct kdsModule;

typedef kStatus (kmodExtensionHandler)(struct kmodExtension*, 
				       struct kdefModule*, 
				       struct kdsModule*);


#endif
