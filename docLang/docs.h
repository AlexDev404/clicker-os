#define module(_name) digraph mod##_name

#define component(_name,_api) subgraph component##_name { _name [label=#_name "\n________\l" #_api, shape=box];

#define 
