/**************************************************************
 ** setcursor_class                                          **
 **----------------------------------------------------------**
 ** Sequentialisables sets can produces CURSOR objects by    **
 ** calling their "map" method. such objects are used to     **
 ** browse the set in a particular order (like c++ Iterators)**
 **----------------------------------------------------------**
 ** Initial Release : Pype -- 20.10.00                       **
 **************************************************************/
#ifndef __CURSOR_H
#define __CURSOR_H

typedef struct setcursor_object setcursor_object;

// ! move type in a sequentialized set.
typedef enum setMove {
  SET_SEEKBOF,  SET_SEEKPREV,  SET_SEEKNEXT,  SET_SEEKEOF,  SET_SEEKCURR
} setMove;

typedef enum setCursorState {
  SETCS_NORMAL=0, //!< cursor at any position
  SETCS_ATBOF=1,  //!< cursor at logical beginning of the set
  SETCS_ATEOF=2,  //!< cursor at logical end of the set
  SETCS_INVALID=3,  //!< uninitialised cursor (no position)

  SETCS_DELETED=4, //!< current pointed entry has been deleted
  SETCS_BACKWARD=8, //!< last move's direction was reverse
} setCursorState;

//typedef struct setcursor_object setcursor_object;

typedef setcursor_object *(setcursor_ctor)(set_object *);
typedef void (setcursor_dtor)(setcursor_object*);
typedef setcursor_object *(setcuror_copy)(setcursor_object*);
typedef void*(setcursor_move)(setcursor_object*,setMove);

//! class descriptor structure of setcursor objects
typedef struct setcursor_class {
  int id; 

  setcursor_object *(*ctor)(set_object *it);
  void (*dtor)(setcursor_object *it);
  setcursor_object *(*copy)(setcursor_object *it); //!< copy CTOR
  void* (*move)(setcursor_object* it,setMove to);    
} setcursor_class;

#define setcursor_init(__id,__ctor,__dtor,__copy,__move)\
{ __id,__ctor,__dtor,__copy,__move}


//! the cursor for set enumeration object.
struct setcursor_object {
  setcursor_class *_class; //!< pointer to the class
  set_object *set;        //!< mapped set
  setcursor_object *next,*prev;
  setCursorState stat;    //!< current cursor state
  void *curr;             //!< current viewed item
};

#define setcursor_inherit(__x)\
  __x##cursor_class *_class;   \
  __x##_object *set;          \
  __x##cursor_object *next, *prev;\
  setCursorState stat;        \
  void *curr

#ifdef __AVL_C
avlCursor* avlcCtor(avlTree *it);
void avlcDtor(avlCursor *me);
avlNode *avlcMove(avlCursor *me,setMove to);
#endif

#endif /* cursor.h */
