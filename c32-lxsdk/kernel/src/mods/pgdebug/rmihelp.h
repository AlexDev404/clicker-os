extern int rmijob;

static inline void rmi(void (*fct)(struct console*,char),struct console* c,struct pgSpace* into) 
{
  hydePostJob(rmijob,fct,c,into,HYDE_NOWAIT);
}


static inline void rmii(void (*fct)(struct console*),struct console* c,struct pgSpace* into) 
{
  hydePostJob(rmijob,fct,c,into,HYDE_NOWAIT);
}

#define declare_rmi_console_and_char(fct) \
void __##fct (console* c, char k) {\
if (space == pgCurrSpace()) fct(c,k);\
else {stored_key=k; rmi(fct,c,space);} \
}


#define declare_rmi_console(fct) \
void __##fct (console* c) {\
if (space == pgCurrSpace()) fct(c);\
else rmii(fct,c,space); \
}
