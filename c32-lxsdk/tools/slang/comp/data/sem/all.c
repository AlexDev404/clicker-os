#include "semtools.h"
/* -*- c++ -*- */
/********
 ** Last changes:
 ** 10.2.1 : client_definition_1 : excessive (?) comma removed from the model
 **          patched interface
 ** 21.2.1 : added a rule to enable multi-groups in one <symbols-bloc>
 ** 5.3.1  : bug corrected in last change .
 ***/
int nbmethods=0;
int nbinterfaces=0;
void SemRout_program_1(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:program_1 ");
	FROMSTACK (sons[1 - 1],0);
	ttCREATE_MODEL("kdefService define_services[]={{}};\n\nkdefSyms export_symbols[]={%1{}};",GC_PROGRAM,sons[0],ptr_main);
	REDUCE_STACK(1-1,GC_PROGRAM,ptr_main);
	leave();
}
void SemRout_program_2(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:program_2 ");
	FROMSTACK (sons[2 - 1],0);
	FROMSTACK (sons[2 - 2],1);
	ttSIBLING_LINK (sons[1-1],sons[1]);
	ttCREATE_MODEL("kdefService define_services[]={%2{}};\n\nkdefSyms export_symbols[]={%1{}};",GC_PROGRAM,sons[0],ptr_main);
	REDUCE_STACK(2-1,GC_PROGRAM,ptr_main);
	leave();
}
void SemRout_services_1(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:services_1 ");
	FROMSTACK (sons[1 - 1],0);
	ttCREATE_STANDARD(GC_SERVICES,sons[0],ptr_main);
	REDUCE_STACK(1-1,GC_SERVICES,ptr_main);
	leave();
}
void SemRout_services_2(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:services_2 ");
	FROMSTACK (sons[2 - 1],0);
	FROMSTACK (sons[2 - 2],1);
	ttSIBLING_LINK (sons[1-1],sons[1]);
	ttCREATE_STANDARD(GC_SERVICES,sons[0],ptr_main);
	REDUCE_STACK(2-1,GC_SERVICES,ptr_main);
	leave();
}
void SemRout_services_3(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:services_3 ");
	FROMSTACK (sons[1 - 1],1);
	ttCREATE_STANDARD(GC_SERVICES,sons[0],ptr_main);
 	DISCARD((2 - 1) - 1);
	REDUCE_STACK(2-1,GC_SERVICES,ptr_main);
	leave();
}
void SemRout_services_4(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:services_4 ");
	FROMSTACK (sons[1 - 1],1);
	ttCREATE_STANDARD(GC_SERVICES,sons[0],ptr_main);
 	DISCARD((2 - 1) - 1);
	REDUCE_STACK(2-1,GC_SERVICES,ptr_main);
	leave();
}
// déclare un service. On doit chipoter un peu pour construire le noeud
// qui annonce le nombre d'interfaces.
void SemRout_service_1(void) {
tt_node *number=NULL;
	tt_node *ptr_main=NULL;
	tt_node *sons[3];
	enter(DBSUB," SemRout:service_1 ");
	FROMSTACK (sons[3 - 1],1);
	FROMSTACK (sons[3 - 2],3);
	FROMSTACK (sons[3 - 3],5);
	ttSIBLING_LINK (sons[2-1],sons[2]);
	ttSIBLING_LINK (sons[1-1],sons[1]);
if (nbinterfaces>256) compError("too much interfaces");
sign("making node \"%i\"\n",nbinterfaces);
{
  char *t=(char*)calloc(4);
  sign("target position is %x\n",t);
  sprintf(t,"%i",nbinterfaces);
  number=ttMakeNode(GS_STRING_CST,TT_LITTERAL,t);
}
nbinterfaces=0;
sons[2]->sibling=number;
	ttCREATE_MODEL("{name:%1,policy:%2,%4,{%3}},",GC_SERVICE,sons[0],ptr_main);
 	DISCARD((8 - 1) - 0);
 	DISCARD((8 - 1) - 1);
 	DISCARD((8 - 1) - 3);
 	DISCARD((8 - 1) - 5);
 	DISCARD((8 - 1) - 7);
	REDUCE_STACK(8-1,GC_SERVICE,ptr_main);
	leave();
}
// <interfaces> ::= <interface> ;
void SemRout_interfaces_1(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:interfaces_1 ");
	FROMSTACK (sons[1 - 1],1);
nbinterfaces++;
	ttCREATE_STANDARD(GC_INTERFACES,sons[0],ptr_main);
 	DISCARD((2 - 1) - 1);
	REDUCE_STACK(2-1,GC_INTERFACES,ptr_main);
	leave();
}
// <interfaces> ::= <interfaces> <interface> ;
void SemRout_interfaces_2(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:interfaces_2 ");
	FROMSTACK (sons[2 - 1],1);
	FROMSTACK (sons[2 - 2],2);
	ttSIBLING_LINK (sons[1-1],sons[1]);
nbinterfaces++;
	ttCREATE_STANDARD(GC_INTERFACES,sons[0],ptr_main);
 	DISCARD((3 - 1) - 2);
	REDUCE_STACK(3-1,GC_INTERFACES,ptr_main);
	leave();
}
// <interface> ::= <interface-head>
void SemRout_interface_1(void) {
tt_node *name;
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:interface_1 ");
	FROMSTACK (sons[1 - 1],0);
// récupérer le noeud supplémentaire à partir du contexte
name=ttMakeNode(GC_VOID,TT_LITTERAL,ctxName());
ctxPop();
sons[0]->sibling=name;
	ttCREATE_MODEL("{%2,NULL,%1 NULL}},",GC_INTERFACE,sons[0],ptr_main);
	REDUCE_STACK(1-1,GC_INTERFACE,ptr_main);
	leave();
}
void SemRout_interface_2(void) {
tt_node *name;
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:interface_2 ");
	FROMSTACK (sons[2 - 1],1);
	FROMSTACK (sons[2 - 2],4);
	ttSIBLING_LINK (sons[1-1],sons[1]);
name=ttMakeNode(GC_VOID,TT_LITTERAL,ctxName());
ctxPop();
sons[1]->sibling=name;
	ttCREATE_MODEL("{%3,%2,%1 NULL}},",GC_INTERFACE,sons[0],ptr_main);
 	DISCARD((5 - 1) - 1);
 	DISCARD((5 - 1) - 2);
 	DISCARD((5 - 1) - 4);
	REDUCE_STACK(5-1,GC_INTERFACE,ptr_main);
	leave();
}
// <interface-head>::= interface ( "nom" , {méthodes} )
void SemRout_interface_head_1(void) {
char *methods;
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:interface_head_1 ");
	FROMSTACK (sons[2 - 1],1);
	FROMSTACK (sons[2 - 2],3);
	ttSIBLING_LINK (sons[1-1],sons[1]);
methods=sons[1]->info.lit_value;
methods[strlen(methods)-1]=',';
ctxPush(sons[0]->info.lit_value,NULL,NULL);
	ttCREATE_MODEL("%2",GC_INTERFACE_HEAD,sons[0],ptr_main);
 	DISCARD((6 - 1) - 0);
 	DISCARD((6 - 1) - 1);
 	DISCARD((6 - 1) - 3);
 	DISCARD((6 - 1) - 5);
	REDUCE_STACK(6-1,GC_INTERFACE_HEAD,ptr_main);
	leave();
}
/**
 * La première réduction vers un bloc de texte génère le séparateur
 * entre la partie "symbole" et la partie "services".
 */
// <text>::=<server-bloc>
void SemRout_text_1(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:text_1 ");
	FROMSTACK (sons[1 - 1],0);
	ttCREATE_MODEL("{}};\n\nkdefServer export_servers[]={%1,",GC_TEXT,sons[0],ptr_main);
	REDUCE_STACK(1-1,GC_TEXT,ptr_main);
	leave();
}
/** on ajoute une définition de serveur ;)
 * elle se colle derrière celles existantes et chope une ","
 **/
// <text>::=<text> <server-bloc>
void SemRout_text_2(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:text_2 ");
	FROMSTACK (sons[2 - 1],0);
	FROMSTACK (sons[2 - 2],1);
	ttSIBLING_LINK (sons[1-1],sons[1]);
	ttCREATE_MODEL("%1%2,",GC_TEXT,sons[0],ptr_main);
	REDUCE_STACK(2-1,GC_TEXT,ptr_main);
	leave();
}
// <text>::= 'symbols' <sb> 'end'
void SemRout_text_3(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:text_3 ");
	FROMSTACK (sons[1 - 1],1);
	ttCREATE_MODEL("%1,{}};\n\nkdefServer export_servers[]={",GC_TEXT,sons[0],ptr_main);
 	DISCARD((3 - 1) - 0);
 	DISCARD((3 - 1) - 2);
	REDUCE_STACK(3-1,GC_TEXT,ptr_main);
	leave();
}
// <text>::= <text> 'symbols' <sb> 'end'
void SemRout_text_4(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:text_4 ");
	FROMSTACK (sons[2 - 1],1);
	FROMSTACK (sons[2 - 2],3);
	ttSIBLING_LINK (sons[1-1],sons[1]);
	ttCREATE_MODEL("%2,%1",GC_TEXT,sons[0],ptr_main);
 	DISCARD((4 - 1) - 1);
 	DISCARD((4 - 1) - 3);
	REDUCE_STACK(4-1,GC_TEXT,ptr_main);
	leave();
}
// <text>::= <c-statement>
void SemRout_text_5(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[0];
	enter(DBSUB," SemRout:text_5 ");
	ttCREATE_MODEL("{}};\n\nkdefServer export_servers[]={",GC_TEXT,NULL,ptr_main);
 	DISCARD((1 - 1) - 0);
	REDUCE_STACK(1-1,GC_TEXT,ptr_main);
	leave();
}
// <text>::= <text> <c-statement>
void SemRout_text_6(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:text_6 ");
	FROMSTACK (sons[1 - 1],1);
	ttCREATE_STANDARD(GC_TEXT,sons[0],ptr_main);
 	DISCARD((2 - 1) - 1);
	REDUCE_STACK(2-1,GC_TEXT,ptr_main);
	leave();
}
// <text>::= <text> <c-function>
void SemRout_text_7(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:text_7 ");
	FROMSTACK (sons[1 - 1],1);
	ttCREATE_STANDARD(GC_TEXT,sons[0],ptr_main);
 	DISCARD((2 - 1) - 1);
	REDUCE_STACK(2-1,GC_TEXT,ptr_main);
	leave();
}
// <text>::= <c-function>
void SemRout_text_8(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[0];
	enter(DBSUB," SemRout:text_8 ");
	ttCREATE_MODEL("{}};\n\nkdefServer export_servers[]={",GC_TEXT,NULL,ptr_main);
 	DISCARD((1 - 1) - 0);
	REDUCE_STACK(1-1,GC_TEXT,ptr_main);
	leave();
}
// <text>::=<client-def>
void SemRout_text_9(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:text_9 ");
	FROMSTACK (sons[1 - 1],0);
addClient(sons[0]);
	ttCREATE_MODEL("{}};\n\nkdefServer export_servers[]={",GC_TEXT,sons[0],ptr_main);
	REDUCE_STACK(1-1,GC_TEXT,ptr_main);
	leave();
}
/** on ajoute une définition de client ;)
 * elle se colle derrière celles existantes et chope une ","
 **/
// <text>::=<text> <client-def>
void SemRout_text_a(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:text_a ");
	FROMSTACK (sons[2 - 1],0);
	FROMSTACK (sons[2 - 2],1);
	ttSIBLING_LINK (sons[1-1],sons[1]);
addClient(sons[1]);
	ttCREATE_MODEL("%1",GC_TEXT,sons[0],ptr_main);
	REDUCE_STACK(2-1,GC_TEXT,ptr_main);
	leave();
}
// <server-header> ::= server ("service-name" , "server-name")
// traduction = chemin d'accès au serveur.
// On place le nom du serveur dans le nom du contexte.
void SemRout_server_header_1(void) {
char /**service,*/ *server;
char *path;
//int svclen,svrlen;
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:server_header_1 ");
	FROMSTACK (sons[2 - 1],1);
	FROMSTACK (sons[2 - 2],3);
	ttSIBLING_LINK (sons[1-1],sons[1]);
server=sons[1]->info.lit_value;
flushImplements();
ctxPush(server,ctxMakeSpec(SF_MODL,(declmod*)sons[0]->info.lit_value),NULL);
	ttCREATE_MODEL("id:{name:%1},service:{name:%2}",GC_SERVER_HEADER,sons[0],ptr_main);
 	DISCARD((6 - 1) - 0);
 	DISCARD((6 - 1) - 1);
 	DISCARD((6 - 1) - 3);
 	DISCARD((6 - 1) - 5);
	REDUCE_STACK(6-1,GC_SERVER_HEADER,ptr_main);
	leave();
}
/**
 * les règles pour les serveurs seront traduites dans un tableau
 * de définition de serveurs du type kdefServer.
 **/
// <server-bloc> ::= <server-header> <commands> endserver
void SemRout_server_bloc_1(void) {
tt_node *imps;
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:server_bloc_1 ");
	FROMSTACK (sons[2 - 1],1);
	FROMSTACK (sons[2 - 2],2);
	ttSIBLING_LINK (sons[1-1],sons[1]);
imps=(tt_node *)extractImplements();
if (imps) {
  tt_node *imps_command=NULL;
  ttCREATE_MODEL("imps:%1_implements",GC_VOID,imps,imps_command);
  sons[1]->sibling=imps_command;
}
ctxPop();
	ttCREATE_MODEL("{%1,%2 %3}\n",GC_SERVER_BLOC,sons[0],ptr_main);
 	DISCARD((3 - 1) - 2);
	REDUCE_STACK(3-1,GC_SERVER_BLOC,ptr_main);
	leave();
}
// <scl>::=<server-command>
void SemRout_server_commands_list_1(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:server_commands_list_1 ");
	FROMSTACK (sons[1 - 1],0);
	ttCREATE_STANDARD(GC_SERVER_COMMANDS_LIST,sons[0],ptr_main);
	REDUCE_STACK(1-1,GC_SERVER_COMMANDS_LIST,ptr_main);
	leave();
}
// <scl>::=<scl> <c-statement>
void SemRout_server_commands_list_2(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:server_commands_list_2 ");
	FROMSTACK (sons[1 - 1],1);
	ttCREATE_STANDARD(GC_SERVER_COMMANDS_LIST,sons[0],ptr_main);
 	DISCARD((2 - 1) - 1);
	REDUCE_STACK(2-1,GC_SERVER_COMMANDS_LIST,ptr_main);
	leave();
}
// <scl>::=<scl> <server-command>
void SemRout_server_commands_list_3(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:server_commands_list_3 ");
	FROMSTACK (sons[2 - 1],0);
	FROMSTACK (sons[2 - 2],1);
	ttSIBLING_LINK (sons[1-1],sons[1]);
	ttCREATE_MODEL("%1\n %2",GC_SERVER_COMMANDS_LIST,sons[0],ptr_main);
	REDUCE_STACK(2-1,GC_SERVER_COMMANDS_LIST,ptr_main);
	leave();
}
/**
 * règles du type open/close/respawn/sleep/wake
 * on suppose que <server-method> génère le bon préfixe pour construire
 * la structure.
 */
void SemRout_server_command_1(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:server_command_1 ");
	FROMSTACK (sons[2 - 1],0);
	FROMSTACK (sons[2 - 2],1);
	ttSIBLING_LINK (sons[1-1],sons[1]);
declare(ttGetLitteral(sons[1]),ctxSpec(SF_CLSS));
	ttCREATE_MODEL("%1:%2,",GC_SERVER_COMMAND,sons[0],ptr_main);
ctxPopSpec();
	REDUCE_STACK(2-1,GC_SERVER_COMMAND,ptr_main);
	leave();
}
/**
 * règle pour _private_
 */
void SemRout_server_command_2(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:server_command_2 ");
	FROMSTACK (sons[1 - 1],1);
declare (ttGetLitteral(sons[0]),XSYM);
	ttCREATE_MODEL("private:&%1,",GC_SERVER_COMMAND,sons[0],ptr_main);
 	DISCARD((3 - 1) - 0);
 	DISCARD((3 - 1) - 2);
	REDUCE_STACK(3-1,GC_SERVER_COMMAND,ptr_main);
	leave();
}
// <server-command> ::= implements ("interface-name") <methods> end
/* This should:
   1) retrieve the interface name and methods definitions
   2) make a tree with the implement definition
   3) generates the implementation entry into the "normal" tree.
*/
void SemRout_server_command_3(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:server_command_3 ");
	FROMSTACK (sons[2 - 1],1);
	FROMSTACK (sons[2 - 2],3);
	ttSIBLING_LINK (sons[1-1],sons[1]);
// this should make the definition of XXX from the sub-tree and then
// replace it by a litteral node for XXX.
addImplement(sons[0],sons[1]);
	ttCREATE_MODEL("",GC_SERVER_COMMAND,sons[0],ptr_main);
 	DISCARD((6 - 1) - 0);
 	DISCARD((6 - 1) - 1);
 	DISCARD((6 - 1) - 3);
 	DISCARD((6 - 1) - 5);
	REDUCE_STACK(6-1,GC_SERVER_COMMAND,ptr_main);
	leave();
}
/**
 * règle pour _thread_
 */
void SemRout_server_command_4(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:server_command_4 ");
	FROMSTACK (sons[2 - 1],1);
	FROMSTACK (sons[2 - 2],3);
	ttSIBLING_LINK (sons[1-1],sons[1]);
declare (ttGetLitteral(sons[1]),XSYM);
	ttCREATE_MODEL("thread_name:%1,thread_target:(struct kThread**)&%2,",GC_SERVER_COMMAND,sons[0],ptr_main);
 	DISCARD((6 - 1) - 0);
 	DISCARD((6 - 1) - 1);
 	DISCARD((6 - 1) - 3);
 	DISCARD((6 - 1) - 5);
	REDUCE_STACK(6-1,GC_SERVER_COMMAND,ptr_main);
	leave();
}
/**
 * règle pour _queue_
 */
void SemRout_server_command_5(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:server_command_5 ");
	FROMSTACK (sons[2 - 1],1);
	FROMSTACK (sons[2 - 2],3);
	ttSIBLING_LINK (sons[1-1],sons[1]);
declare (ttGetLitteral(sons[1]),XSYM);
	ttCREATE_MODEL("queue_name:%1,queue_target:(struct kQueue**)&%2,",GC_SERVER_COMMAND,sons[0],ptr_main);
 	DISCARD((6 - 1) - 0);
 	DISCARD((6 - 1) - 1);
 	DISCARD((6 - 1) - 3);
 	DISCARD((6 - 1) - 5);
	REDUCE_STACK(6-1,GC_SERVER_COMMAND,ptr_main);
	leave();
}
void SemRout_methods_1(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:methods_1 ");
	FROMSTACK (sons[1 - 1],0);
	ttCREATE_STANDARD(GC_METHODS,sons[0],ptr_main);
	REDUCE_STACK(1-1,GC_METHODS,ptr_main);
	leave();
}
void SemRout_methods_2(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:methods_2 ");
	FROMSTACK (sons[2 - 1],0);
	FROMSTACK (sons[2 - 2],1);
	ttSIBLING_LINK (sons[1-1],sons[1]);
	ttCREATE_MODEL("%1,%2",GC_METHODS,sons[0],ptr_main);
	REDUCE_STACK(2-1,GC_METHODS,ptr_main);
	leave();
}
void SemRout_methods_3(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:methods_3 ");
	FROMSTACK (sons[1 - 1],1);
	ttCREATE_STANDARD(GC_METHODS,sons[0],ptr_main);
 	DISCARD((2 - 1) - 1);
	REDUCE_STACK(2-1,GC_METHODS,ptr_main);
	leave();
}
void SemRout_method_1(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:method_1 ");
	FROMSTACK (sons[2 - 1],0);
	FROMSTACK (sons[2 - 2],2);
	ttSIBLING_LINK (sons[1-1],sons[1]);
nbmethods++;
declare(ttGetLitteral(sons[1]),XMETHOD);
	ttCREATE_MODEL("{id:{name:%1},proc:%2}",GC_METHOD,sons[0],ptr_main);
 	DISCARD((5 - 1) - 0);
 	DISCARD((5 - 1) - 1);
 	DISCARD((5 - 1) - 3);
	REDUCE_STACK(5-1,GC_METHOD,ptr_main);
	leave();
}
void SemRout_server_method_1(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[0];
	enter(DBSUB," SemRout:server_method_1 ");
ctxPushSpec(ctxMakeSpec(SF_CLSS,XINIT));
	ttCREATE_MODEL("open",GC_SERVER_METHOD,NULL,ptr_main);
 	DISCARD((1 - 1) - 0);
	REDUCE_STACK(1-1,GC_SERVER_METHOD,ptr_main);
	leave();
}
void SemRout_server_method_2(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[0];
	enter(DBSUB," SemRout:server_method_2 ");
ctxPushSpec(ctxMakeSpec(SF_CLSS,XINIT));
	ttCREATE_MODEL("close",GC_SERVER_METHOD,NULL,ptr_main);
 	DISCARD((1 - 1) - 0);
	REDUCE_STACK(1-1,GC_SERVER_METHOD,ptr_main);
	leave();
}
void SemRout_server_method_3(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[0];
	enter(DBSUB," SemRout:server_method_3 ");
ctxPushSpec(ctxMakeSpec(SF_CLSS,XINIT));
	ttCREATE_MODEL("respawn",GC_SERVER_METHOD,NULL,ptr_main);
 	DISCARD((1 - 1) - 0);
	REDUCE_STACK(1-1,GC_SERVER_METHOD,ptr_main);
	leave();
}
void SemRout_server_method_4(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[0];
	enter(DBSUB," SemRout:server_method_4 ");
ctxPushSpec(ctxMakeSpec(SF_CLSS,XACTIVITY));
	ttCREATE_MODEL("sl",GC_SERVER_METHOD,NULL,ptr_main);
 	DISCARD((1 - 1) - 0);
	REDUCE_STACK(1-1,GC_SERVER_METHOD,ptr_main);
	leave();
}
void SemRout_server_method_5(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[0];
	enter(DBSUB," SemRout:server_method_5 ");
ctxPushSpec(ctxMakeSpec(SF_CLSS,XACTIVITY));
	ttCREATE_MODEL("wk",GC_SERVER_METHOD,NULL,ptr_main);
 	DISCARD((1 - 1) - 0);
	REDUCE_STACK(1-1,GC_SERVER_METHOD,ptr_main);
	leave();
}
// <...> export ( "..." ) <nom> <...>
void SemRout_xport_1(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:xport_1 ");
	FROMSTACK (sons[2 - 1],1);
	FROMSTACK (sons[2 - 2],3);
	ttSIBLING_LINK (sons[1-1],sons[1]);
declare(ttGetLitteral(sons[1]),XSYM);
	ttCREATE_MODEL("{KDSX_SYMBOL,%1,&%2}",GC_XPORT,sons[0],ptr_main);
 	DISCARD((7 - 1) - 0);
 	DISCARD((7 - 1) - 1);
 	DISCARD((7 - 1) - 2);
 	DISCARD((7 - 1) - 4);
 	DISCARD((7 - 1) - 6);
	REDUCE_STACK(7-1,GC_XPORT,ptr_main);
	leave();
}
// <...> objexp ( "..." ) <nom> <...>
void SemRout_objxport_1(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:objxport_1 ");
	FROMSTACK (sons[2 - 1],1);
	FROMSTACK (sons[2 - 2],3);
	ttSIBLING_LINK (sons[1-1],sons[1]);
declare(ttGetLitteral(sons[1]),XSYM);
	ttCREATE_MODEL("{KDSX_SYMBOL|(KDS_OBJECT<<8),%1,&%2}",GC_OBJXPORT,sons[0],ptr_main);
 	DISCARD((6 - 1) - 0);
 	DISCARD((6 - 1) - 1);
 	DISCARD((6 - 1) - 3);
 	DISCARD((6 - 1) - 5);
	REDUCE_STACK(6-1,GC_OBJXPORT,ptr_main);
	leave();
}
// export ( "..." ) <nom> <...>
void SemRout_xport_2(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:xport_2 ");
	FROMSTACK (sons[2 - 1],1);
	FROMSTACK (sons[2 - 2],3);
	ttSIBLING_LINK (sons[1-1],sons[1]);
declare(ttGetLitteral(sons[1]),XSYM);
	ttCREATE_MODEL("{KDSX_SYMBOL,%1,&%2}",GC_XPORT,sons[0],ptr_main);
 	DISCARD((6 - 1) - 0);
 	DISCARD((6 - 1) - 1);
 	DISCARD((6 - 1) - 3);
 	DISCARD((6 - 1) - 5);
	REDUCE_STACK(6-1,GC_XPORT,ptr_main);
	leave();
}
// objexp ( "..." ) <nom> <...>
void SemRout_objxport_2(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:objxport_2 ");
	FROMSTACK (sons[2 - 1],1);
	FROMSTACK (sons[2 - 2],3);
	ttSIBLING_LINK (sons[1-1],sons[1]);
declare(ttGetLitteral(sons[1]),XSYM);
	ttCREATE_MODEL("{KDSX_SYMBOL|(KDS_OBJECT<<8),%1,&%2}",GC_OBJXPORT,sons[0],ptr_main);
 	DISCARD((6 - 1) - 0);
 	DISCARD((6 - 1) - 1);
 	DISCARD((6 - 1) - 3);
 	DISCARD((6 - 1) - 5);
	REDUCE_STACK(6-1,GC_OBJXPORT,ptr_main);
	leave();
}
void SemRout_xport_3(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:xport_3 ");
	FROMSTACK (sons[2 - 1],0);
	FROMSTACK (sons[2 - 2],2);
	ttSIBLING_LINK (sons[1-1],sons[1]);
declare(ttGetLitteral(sons[1]),XMETHOD);
	ttCREATE_MODEL("{KDSX_SYMBOL,%1,%2}",GC_XPORT,sons[0],ptr_main);
 	DISCARD((5 - 1) - 0);
 	DISCARD((5 - 1) - 1);
 	DISCARD((5 - 1) - 3);
	REDUCE_STACK(5-1,GC_XPORT,ptr_main);
	leave();
}
// <...> export ( "..." ) <nom> <...>
void SemRout_import_1(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:import_1 ");
	FROMSTACK (sons[2 - 1],1);
	FROMSTACK (sons[2 - 2],3);
	ttSIBLING_LINK (sons[1-1],sons[1]);
declare(ttGetLitteral(sons[1]),XSYM);
	ttCREATE_MODEL("{KDSX_IMPORT,%1,&%2}",GC_XPORT,sons[0],ptr_main);
 	DISCARD((7 - 1) - 0);
 	DISCARD((7 - 1) - 1);
 	DISCARD((7 - 1) - 2);
 	DISCARD((7 - 1) - 4);
 	DISCARD((7 - 1) - 6);
	REDUCE_STACK(7-1,GC_XPORT,ptr_main);
	leave();
}
// export ( "..." ) <nom> <...>
void SemRout_import_2(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:import_2 ");
	FROMSTACK (sons[2 - 1],1);
	FROMSTACK (sons[2 - 2],3);
	ttSIBLING_LINK (sons[1-1],sons[1]);
declare(ttGetLitteral(sons[1]),XSYM);
	ttCREATE_MODEL("{KDSX_IMPORT,%1,&%2}",GC_XPORT,sons[0],ptr_main);
 	DISCARD((6 - 1) - 0);
 	DISCARD((6 - 1) - 1);
 	DISCARD((6 - 1) - 3);
 	DISCARD((6 - 1) - 5);
	REDUCE_STACK(6-1,GC_XPORT,ptr_main);
	leave();
}
// <sb> ::= <xport>
void SemRout_symbols_bloc_1(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:symbols_bloc_1 ");
	FROMSTACK (sons[1 - 1],0);
	ttCREATE_STANDARD(GC_SYMBOLS_BLOC,sons[0],ptr_main);
	REDUCE_STACK(1-1,GC_SYMBOLS_BLOC,ptr_main);
	leave();
}
// <sb> ::= <sb> <xport>
void SemRout_symbols_bloc_2(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:symbols_bloc_2 ");
	FROMSTACK (sons[2 - 1],0);
	FROMSTACK (sons[2 - 2],1);
	ttSIBLING_LINK (sons[1-1],sons[1]);
	ttCREATE_MODEL("%1,\n%2",GC_SYMBOLS_BLOC,sons[0],ptr_main);
	REDUCE_STACK(2-1,GC_SYMBOLS_BLOC,ptr_main);
	leave();
}
void SemRout_symbols_bloc_3(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:symbols_bloc_3 ");
	FROMSTACK (sons[1 - 1],0);
	ttCREATE_STANDARD(GC_SYMBOLS_BLOC,sons[0],ptr_main);
	REDUCE_STACK(1-1,GC_SYMBOLS_BLOC,ptr_main);
	leave();
}
// <sb> ::= <sb> <xport>
void SemRout_symbols_bloc_4(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:symbols_bloc_4 ");
	FROMSTACK (sons[2 - 1],0);
	FROMSTACK (sons[2 - 2],1);
	ttSIBLING_LINK (sons[1-1],sons[1]);
	ttCREATE_MODEL("%1,\n%2",GC_SYMBOLS_BLOC,sons[0],ptr_main);
	REDUCE_STACK(2-1,GC_SYMBOLS_BLOC,ptr_main);
	leave();
}
// <sb> ::= group ( "..." ) <sb> end
void SemRout_symbols_bloc_5(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:symbols_bloc_5 ");
	FROMSTACK (sons[2 - 1],1);
	FROMSTACK (sons[2 - 2],3);
	ttSIBLING_LINK (sons[1-1],sons[1]);
	ttCREATE_MODEL("{KDSX_GROUP,%1,NULL},\n%2,\n{KDSX_ENDGROUP,NULL,NULL}",GC_SYMBOLS_BLOC,sons[0],ptr_main);
 	DISCARD((6 - 1) - 0);
 	DISCARD((6 - 1) - 1);
 	DISCARD((6 - 1) - 3);
 	DISCARD((6 - 1) - 5);
	REDUCE_STACK(6-1,GC_SYMBOLS_BLOC,ptr_main);
	leave();
}
// <sb> ::= <sb> group("...") <sb> end
void SemRout_symbols_bloc_6(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[3];
	enter(DBSUB," SemRout:symbols_bloc_6 ");
	FROMSTACK (sons[3 - 1],1);
	FROMSTACK (sons[3 - 2],3);
	FROMSTACK (sons[3 - 3],6);
	ttSIBLING_LINK (sons[2-1],sons[2]);
	ttSIBLING_LINK (sons[1-1],sons[1]);
	ttCREATE_MODEL("%1,\n{KDSX_GROUP,%2,NULL},\n%3,\n{KDSX_ENDGROUP,NULL,NULL}\n",GC_SYMBOLS_BLOC,sons[0],ptr_main);
 	DISCARD((7 - 1) - 1);
 	DISCARD((7 - 1) - 2);
 	DISCARD((7 - 1) - 4);
 	DISCARD((7 - 1) - 6);
	REDUCE_STACK(7-1,GC_SYMBOLS_BLOC,ptr_main);
	leave();
}
// <sb> ::= <ox>
void SemRout_symbols_bloc_7(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:symbols_bloc_7 ");
	FROMSTACK (sons[1 - 1],0);
	ttCREATE_STANDARD(GC_SYMBOLS_BLOC,sons[0],ptr_main);
	REDUCE_STACK(1-1,GC_SYMBOLS_BLOC,ptr_main);
	leave();
}
// <sb> ::= <sb> <ox>
void SemRout_symbols_bloc_8(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[2];
	enter(DBSUB," SemRout:symbols_bloc_8 ");
	FROMSTACK (sons[2 - 1],0);
	FROMSTACK (sons[2 - 2],1);
	ttSIBLING_LINK (sons[1-1],sons[1]);
	ttCREATE_MODEL("%1,\n%2",GC_SYMBOLS_BLOC,sons[0],ptr_main);
	REDUCE_STACK(2-1,GC_SYMBOLS_BLOC,ptr_main);
	leave();
}
/**
 *  Routines générant une liste de symboles (seul le dernier est conservé)
 *  si input = '(', on lance en plus la lecture des blocs de parenthèses puis
 *  de crochets '{' et '}' et on génère <c-function> plutôt que <c-ids>
 */
void SemRout_c_id_1(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:c_id_1 ");
	FROMSTACK (sons[1 - 1],0);
	ttCREATE_STANDARD(GC_C_ID,sons[0],ptr_main);
	REDUCE_STACK(1-1,GC_C_ID,ptr_main);
	leave();
}
void SemRout_c_id_2(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:c_id_2 ");
	FROMSTACK (sons[1 - 1],1);
	ttCREATE_STANDARD(GC_C_ID,sons[0],ptr_main);
 	DISCARD((2 - 1) - 1);
	REDUCE_STACK(2-1,GC_C_ID,ptr_main);
	leave();
}
void SemRout_c_star_1(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:c_star_1 ");
	FROMSTACK (sons[1 - 1],0);
	ttCREATE_STANDARD(GC_C_STAR,sons[0],ptr_main);
	REDUCE_STACK(1-1,GC_C_STAR,ptr_main);
	leave();
}
void SemRout_c_star_2(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:c_star_2 ");
	FROMSTACK (sons[1 - 1],0);
	ttCREATE_STANDARD(GC_C_STAR,sons[0],ptr_main);
 	DISCARD((2 - 1) - 0);
	REDUCE_STACK(2-1,GC_C_STAR,ptr_main);
	leave();
}
void SemRout_c_ids_1(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:c_ids_1 ");
	FROMSTACK (sons[1 - 1],0);
if (function_starts()) {
  eatup_function(1);
	ttCREATE_STANDARD(GC_C_FUNCTION,sons[0],ptr_main);
  REDUCE_STACK(0,GC_C_FUNCTION,ptr_main);
} else {
	ttCREATE_STANDARD(GC_C_IDS,sons[0],ptr_main);
  REDUCE_STACK(0,GC_C_IDS,ptr_main);
  }
	leave();
}
void SemRout_c_ids_2(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:c_ids_2 ");
	FROMSTACK (sons[1 - 1],0);
if (function_starts()) {
  eatup_function(1);
	ttCREATE_STANDARD(GC_C_FUNCTION,sons[0],ptr_main);
    DISCARD(1);
  REDUCE_STACK(1,GC_C_FUNCTION,ptr_main);
} else {
	ttCREATE_STANDARD(GC_C_IDS,sons[0],ptr_main);
    DISCARD(1);
  REDUCE_STACK(1,GC_C_IDS,ptr_main);
  }
	leave();
}
/*
 *  SEMROUT c_ids,3
 *RULE n,n,y
 *if (function_starts()) {
 *eatup_function(1);
 *STANDARD C_FUNCTION
 *DISCARD(2);
 *DISCARD(1);
 *REDUCE_STACK(2,GC_C_FUNCTION,ptr_main);
 *} else {
 *STANDARD C_IDS
 *DISCARD(2);
 *DISCARD(1);
 *REDUCE_STACK(2,GC_C_IDS,ptr_main);
 *}
 *MANUAL_ENDROUT
 */
void SemRout_c_ids_4(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:c_ids_4 ");
	FROMSTACK (sons[1 - 1],0);
if (function_starts()) {
  eatup_function(1);
	ttCREATE_STANDARD(GC_C_FUNCTION,sons[0],ptr_main);
    DISCARD(1);
  REDUCE_STACK(1,GC_C_FUNCTION,ptr_main);
} else {
	ttCREATE_STANDARD(GC_C_IDS,sons[0],ptr_main);
    DISCARD(1);
  REDUCE_STACK(1,GC_C_IDS,ptr_main);
  }
	leave();
}
void SemRout_c_statement_1(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[0];
	enter(DBSUB," SemRout:c_statement_1 ");
	ttCREATE_STANDARD(GC_C_STATEMENT,NULL,ptr_main);
 	DISCARD((1 - 1) - 0);
	REDUCE_STACK(1-1,GC_C_STATEMENT,ptr_main);
	leave();
}
void SemRout_c_statement_2(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[0];
	enter(DBSUB," SemRout:c_statement_2 ");
	ttCREATE_STANDARD(GC_C_STATEMENT,NULL,ptr_main);
 	DISCARD((2 - 1) - 0);
 	DISCARD((2 - 1) - 1);
	REDUCE_STACK(2-1,GC_C_STATEMENT,ptr_main);
	leave();
}
void SemRout_c_statement_3(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[0];
	enter(DBSUB," SemRout:c_statement_3 ");
	ttCREATE_STANDARD(GC_C_STATEMENT,NULL,ptr_main);
 	DISCARD((2 - 1) - 0);
 	DISCARD((2 - 1) - 1);
	REDUCE_STACK(2-1,GC_C_STATEMENT,ptr_main);
	leave();
}
void SemRout_c_preprocess_1(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[0];
	enter(DBSUB," SemRout:c_preprocess_1 ");
	ttCREATE_STANDARD(GC_C_PREPROCESS,NULL,ptr_main);
 	DISCARD((1 - 1) - 0);
	REDUCE_STACK(1-1,GC_C_PREPROCESS,ptr_main);
	leave();
}
void SemRout_c_preprocess_2(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[0];
	enter(DBSUB," SemRout:c_preprocess_2 ");
	ttCREATE_STANDARD(GC_C_PREPROCESS,NULL,ptr_main);
 	DISCARD((1 - 1) - 0);
	REDUCE_STACK(1-1,GC_C_PREPROCESS,ptr_main);
	leave();
}
//extern int input;
void SemRout_c_preprocess_3(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[0];
	enter(DBSUB," SemRout:c_preprocess_3 ");
//eatup_comment();
//input=scan();
	ttCREATE_STANDARD(GC_C_PREPROCESS,NULL,ptr_main);
 	DISCARD((1 - 1) - 0);
	REDUCE_STACK(1-1,GC_C_PREPROCESS,ptr_main);
	leave();
}
void SemRout_c_preprocess_4(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[0];
	enter(DBSUB," SemRout:c_preprocess_4 ");
	ttCREATE_STANDARD(GC_C_PREPROCESS,NULL,ptr_main);
 	DISCARD((3 - 1) - 0);
 	DISCARD((3 - 1) - 1);
 	DISCARD((3 - 1) - 2);
	REDUCE_STACK(3-1,GC_C_PREPROCESS,ptr_main);
	leave();
}
void SemRout_c_expression_1(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[0];
	enter(DBSUB," SemRout:c_expression_1 ");
	ttCREATE_STANDARD(GC_C_EXPRESSION,NULL,ptr_main);
 	DISCARD((1 - 1) - 0);
	REDUCE_STACK(1-1,GC_C_EXPRESSION,ptr_main);
	leave();
}
void SemRout_c_expression_2(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[0];
	enter(DBSUB," SemRout:c_expression_2 ");
	ttCREATE_STANDARD(GC_C_EXPRESSION,NULL,ptr_main);
 	DISCARD((1 - 1) - 0);
	REDUCE_STACK(1-1,GC_C_EXPRESSION,ptr_main);
	leave();
}
void SemRout_c_function_1(void) {
	tt_node *ptr_main=NULL;
	tt_node *sons[1];
	enter(DBSUB," SemRout:c_function_1 ");
	FROMSTACK (sons[1 - 1],1);
eatup_function(1);
	ttCREATE_STANDARD(GC_C_FUNCTION,sons[0],ptr_main);
 	DISCARD((2 - 1) - 1);
	REDUCE_STACK(2-1,GC_C_FUNCTION,ptr_main);
	leave();
}
/* fonctions pour l'ajout de "client"
 */
// ajoute un client utilisant une interface "custom"
void SemRout_client_definition_1(void) {
char *methods;
char *target;
	tt_node *ptr_main=NULL;
	tt_node *sons[4];
	enter(DBSUB," SemRout:client_definition_1 ");
	FROMSTACK (sons[4 - 1],1);
	FROMSTACK (sons[4 - 2],3);
	FROMSTACK (sons[4 - 3],5);
	FROMSTACK (sons[4 - 4],7);
	ttSIBLING_LINK (sons[3-1],sons[3]);
	ttSIBLING_LINK (sons[2-1],sons[2]);
	ttSIBLING_LINK (sons[1-1],sons[1]);
methods=sons[2]->info.lit_value;
methods[strlen(methods)-1]=',';
declare(ttGetLitteral(sons[3]),XCLIENT);
	ttCREATE_MODEL("{service:%1, interface:%2, &%4, %3 NULL}}",GC_CLIENT_DEFINITION,sons[0],ptr_main);
 	DISCARD((10 - 1) - 0);
 	DISCARD((10 - 1) - 1);
 	DISCARD((10 - 1) - 3);
 	DISCARD((10 - 1) - 5);
 	DISCARD((10 - 1) - 7);
 	DISCARD((10 - 1) - 9);
	REDUCE_STACK(10-1,GC_CLIENT_DEFINITION,ptr_main);
	leave();
}
// ajoute un client utilisant une interface bien connue.
void SemRout_client_definition_2(void) {
char *target;
	tt_node *ptr_main=NULL;
	tt_node *sons[3];
	enter(DBSUB," SemRout:client_definition_2 ");
	FROMSTACK (sons[3 - 1],1);
	FROMSTACK (sons[3 - 2],3);
	FROMSTACK (sons[3 - 3],5);
	ttSIBLING_LINK (sons[2-1],sons[2]);
	ttSIBLING_LINK (sons[1-1],sons[1]);
declare(ttGetLitteral(sons[2]),XCLIENT);
	ttCREATE_MODEL("{service:%1, interface:%2, &%3, {NULL}}",GC_CLIENT_DEFINITION,sons[0],ptr_main);
 	DISCARD((8 - 1) - 0);
 	DISCARD((8 - 1) - 1);
 	DISCARD((8 - 1) - 3);
 	DISCARD((8 - 1) - 5);
 	DISCARD((8 - 1) - 7);
	REDUCE_STACK(8-1,GC_CLIENT_DEFINITION,ptr_main);
	leave();
}
