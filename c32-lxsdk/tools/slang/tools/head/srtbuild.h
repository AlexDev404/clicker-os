/* declaration des fonctions utilisees par le constructeur 
   de table SR */

void ProcessCommandLine(int nb,char *cmline[]);
void Initialize(void);
int ReadGrammar(void);
void BuildShiftList(int clss);
void BuildReduce(ushort inp,ushort stk);
void CreateDistClass(void);
void ProcessShift(void);
void ProcessReduce(void);
void WriteFiles(void);

extern int nbBugs;
