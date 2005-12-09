
typedef struct pidnfo {
  kPid pid;
  kProcess* proc;
} pidnfo;

enum subPannelChoice {THREADS_PANNEL,RESOURCES_PANNEL,SPACE_PANNEL};
typedef void (dbp_type)(pgSpace*);

void procmanDisplay(console *con);
