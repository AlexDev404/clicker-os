/* structures for writing system resources for user programs
 *
 * initial release: pype, dunno when
 * last debug:
 * pype@21.11.05 - switched to AUTOSIZE for GCC3
 */



#ifndef __RESOURCE_H
#define __RESOURCE_H
#include <sys/mutex.h>
#define kresDescriptor void

//! structure for systemcalls parameters passing.
typedef struct kresParams {
  dword params[7];
  word rid,mid;
} kresParams;

//! defines place of logical arguments in kresParams structure.
#define KPARAM1(p) p->params[4]
#define KPARAM2(p) p->params[6]
#define KPARAM3(p) p->params[5]
#define KPARAM4(p) p->params[1]
#define KPARAM5(p) p->params[0]

enum kresStatus {
  KRES_FREE=0, //!< unused slot
  KRES_USED=1, //!< used slot
  KRES_NOKILL=0, //!< nothing to be done if process exits
  KRES_CALLKILL=2, //!< call the "kill" method if process exits
};
struct kResource;
typedef int (kresMethod)(struct kResource*, kresParams*);

typedef struct kresClass {
  char *id;
  int nbMethods;
  kresDescriptor* (*new)(struct kResource*, kresParams*);
  kStatus (*kill)(struct kResource*);
  kresMethod *method[AUTOSIZE];
} kresClass;

typedef struct kResource {
  kresClass *_class;
  kresDescriptor *descr;
  dword extra;
  word owner; //!< TSS of the resource owner, 0 for shared resource.
  word state; 
} kResource;

typedef struct kresSegment {
  int max; //!< total resource handles
  int avl; //!< first available handle
  kMutex lock;
  kResource handle[0]; //!< handles datas;
} kresSegment;

kresSegment* kresSegmentCtor(int size);
kStatus kresSegmentDtor();
kStatus kresClassRegister(char *shortid,kresClass* _class);
int kresAddResource(kresSegment *seg, kResource *res);

#endif
