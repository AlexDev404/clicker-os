#ifdef __DEBUG__

void specs2html(void);
void node2html(tt_node *me,int depth);
void tree2html(char *filename,char *description,tt_node *root);
void tank2html(tt_node *me);
void env2html(char *description, avlTree *frame);
void context2html(char *filename,char *description);

#else

#define specs2html()
#define node2html(x,y)
#define tree2html(x,y,z)
#define tank2html(x)
#define env2html(x,y)
#define context2html(x,y)
#define stkDump()

#endif




