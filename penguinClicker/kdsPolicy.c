kdsImplement* defSendMsg(koList *ilist, void *msg)
{
  enter(DBKDS|DBMISC,"sendMessage");
  return xleave(kdsImplement*,((ilist)?ilist->data:NULL));
}

koList* defInsert(koList *ilist, kdsImplement *item)
{
  kdsClient *c;
  enter(DBKDS|DBMISC,"insert");
  sign("ending update to clients");
  if (ilist) {
    kdsImplement *imp=(kdsImplement*)ilist->data;
    imp->server->sleep(imp);
    for (c=imp->clients;c;c=c->next) {
      c->stat=KDSC_UPDATE;
      sign(".");
    }
    ((kdsImplement*)ilist->data)->clients=NULL;
  }
  return xleave(koList*,lCons(item,ilist));
}

koList* defRemove(koList *ilist, kdsImplement *item)
{
  koList *p, *q;
  enter(DBKDS|DBMISC,"remove");
  sign("searching");
  for (p=ilist,q=NULL;p && p->data!=item;q=p,p=p->next)
    sign(".");
  sign("done\n");
  if (p) {
    kdsImplement *i=(kdsImplement*)p->data;
    kdsClient *x;
    sign("making server \"%s\"asleep\n",i->server->name);
    i->server->sleep(i);
    sign("sending update message to clients");
    for (x=i->clients; x; x=x->next) {
      x->stat=KDSC_UPDATE;
      sign(".");
    }
    if (q) q->next=p->next;
    else {
      ilist=p->next;
      if (p->next) {
	i=(kdsImplement*) p->next->data;
	i->server->wakeup(i);
      }
    }
  }
  return xleave(koList*,ilist);
}

kdsImplement* defSelect(koList *ilist)
{
  enter(DBMISC|DBKDS,"select");
  return xleave(kdsImplement*,(ilist?ilist->data:NULL));
}
  

kdsPolicy defPolicy={
  defSendMsg,defInsert,defRemove,defSelect
};
