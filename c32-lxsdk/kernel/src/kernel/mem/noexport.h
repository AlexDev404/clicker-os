
#ifndef __MEM_NOEXPORT
#define __MEM_NOEXPORT

#ifdef __COMPONENT__
#define __COMPONENT__ EINSTEIN
#error "__component__ already defined"
#else
#define __COMPONENT__ EINSTEIN
#endif


ia32_descriptor *_segGet(word sel, word ldt);


#endif
