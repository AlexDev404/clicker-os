

typedef struct eMsg {
  eId id; //!< the identification code for the event
  /*!< by looking up the identifier within the local event store,
   *   we will be able to find out the handler informations for
   *   the given event.
   */
  struct eMsg *next; //!< for events chaining
  dword data[2]; //!< a few bits for data inlining.
  /*! the purpose is to allow quick exchange of datas between programs.
   *  it could be (<x>,<y>,<clicked_object>), (<aspace>,<vaddr>) ... 
   *  or whatever we wish. If a response is expected, it would be
   *  wise to include the emitter's PID around here. There is no
   *  enforced PID field because most events will come from well-known
   *  process (servers)
   */
}



//! every eMsg will be stored in an eQueue until a thread read them.
/*! eMsg should be stored in a cell-allocated microkernel area.
 *  Because we want the system to be as reliable as possible, 
 *  we want to ensure that it will always be possible to emit 
 *  kernel events, and we also wish that kernel events never
 *  get lost.
 */

typedef struct eQueue {
  eMsg emergency[2]; //!< a pre-allocated storage for kernel message
  /*!< this is used in case of "NOMEM" only. 
   *   the kernel message will then be added to the emergency[] array
   *   and the thread will be waken up.
   */
  //! counts emergency messages that are present.
  int emergency;
  eMsg *messages; //!< other "normal" message are here.
  /*! those message will be allocated through eventsCellProvider.
   */
} eQueue;


//! enqueue a message to a queue.
/*! special care should be taken for the return value if reliable 
 *  delivery is wished. Among others, a thread wakeup should be 
 *  enforced if the function returns E_EVT_EMERGENCY and a retry
 *  should be performed in case E_EVT_DROPPED.
 */
kError eEnqueue(eQueue *q, eMsg *m)
