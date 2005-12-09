#ifndef __SHOWINFO_H
#define __SHOWINFO_H

#include <sys/display.h>
#include <sys/interrpt.h>
#include <x86/scancode.h>


//! describes an information displayer.
typedef struct nfoShower{
  char *name;  //!< symbolic pannel name
  void (*print)(console *con); //!< refresh method.
  /*!< the refresh method is usually used to install
   *   key actions handlers for that pannel.
   */
} nfoShower;
//------------------------------------------------------------------------
//! one action
/*! this will allow us to have a function started when the key is pressed.
 *  this structure is only used internally to build the set of active 
 *  keys stored in nfoStatus structure
 *  \see nfoSetAction, 
 *///---------------------------------------------------------------------
typedef struct nfoKeyAction{
  char key;    // the key we'll monitor
  void (*action)(console *con,char k); // the action to be started.
} nfoKeyAction;

#define NFO_MAX_SHOWERS 10
#define NFO_MAX_ACTIONS 16

//! state of the information display center
/*! holds all the variable we need to handle kernel information pannels.
 *  all the members of this structure should be considerated as private.
 */
struct nfoStatus{
  int nb;         //!< how much information pannels are registered.
  int Active;     //!< currently active information pannel.
  nfoShower list[NFO_MAX_SHOWERS]; //!< all the registered pannels.
  /*!< nfoRegister() is used to put them here.
   */
  console con;    //!< the console used to display information pannels.
  int nbActions;  //!< how much actions are currently registered.
  nfoKeyAction keyz[NFO_MAX_ACTIONS]; //!< all the registered actions
  /*!< use nfoSetAction to put your key handler here.
   *   The list is flushed every time we switch to another pannel
   */
};

typedef void (nfoDisplayCallback)(struct console*);
typedef void (nfoActionCallback)(struct console*,char);
/*
  #ifndef __MODULE__
  #ifndef __API_SHOWER_H
  kStatus nfoRegister(char *name, nfoDisplayCallback *print);
  kStatus nfoUnregister(char *name,int no);
  void nfoSetAction(char k,nfoActionCallback *action);
  kStatus nfoTest(int no);
  
  #endif
  #endif
*/
#endif
