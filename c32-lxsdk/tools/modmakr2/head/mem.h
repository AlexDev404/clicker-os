#ifndef __MEM_H
#define __MEM_H

typedef struct memObj memObj;
struct memObj;


void *mallB(memObj *obj);
void freeB(memObj *obj,void *ptr);
memObj *newMemObj(int rln,int bSize);
void *freeMemObj(memObj *obj);

#endif
