enum docType {DOC_END, DOC_COMPONENT, DOC_INTERFACE};

typedef struct docEntry {
  enum docType type;
  struct {
    char *name;
    char *descr;
    char *files;
    char *include;
  } item;
} docEntry;

typedef struct docModule {
  char *name;
  char *descr;
  char *files;
  char *include;
  docEntry holds[0];
} docModule;



















docModule module={ .name= "my_mod", .holds = { 

{ .type=DOC_COMPONENT, .item={ .name= "xyz", 
  
   .descr = "xyz component",
   .files = "files.c morefiles.c",
 
//  hello, bye
//  abc, efg, hij
//  ploum
//  pouf
}}, 

{ .type=DOC_COMPONENT, .item={ .name= "abc", 
 
    .include = "http://clicker.sourceforge.net/todo.html"
 
//  oh, no, more, lemmings
}}, 

{ .type=DOC_INTERFACE, .item={ .name= "pouf", 
//  one, more, time
}}, 

{ .type=DOC_INTERFACE, .item={ .name= "efg", 
//  hij
}}, 

{.type=DOC_END}} }; 
