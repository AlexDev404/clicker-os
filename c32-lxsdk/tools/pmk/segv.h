void segv_setup();
void setmainframe();

extern char* segv_operation;
extern void* segv_data[];

#define segv4(m,d1,d2,d3,d4) {segv_operation=m; segv_data[0]=&d1; segv_data[1]=&d2; segv_data[2]=&d3; segv_data[3]=&d4; }

#define segv3(m,d1,d2,d3) {segv_operation=m; segv_data[0]=&d1; segv_data[1]=&d2; segv_data[2]=&d3; }

#define segv2(m,d1,d2) {segv_operation=m; segv_data[0]=&d1; segv_data[1]=&d2; }

#define segv1(m,d1) {segv_operation=m; segv_data[0]=&d1; }

#define segv0(m) segv_operation=m
