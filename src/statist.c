#ifndef STATIST_INCLUDED
#define STATIST_INCLUDED

void linkinfo(pchar lnk)
{
  plink clnk;
  taddr addr;
  plinkdesc lnkdesc;
  pcollect cr;

  str2addr(lnk,&addr);
  clnk=getlink(addr);

  write2log(workchar,1,10,lnk);
  write2log(workchar,1,11,clnk->group);
  write2log(workchar,1,12,clnk->password);
  write2log(workchar,1,13,clnk->security);

  if (clnk->active) write2log(workchar,1,14);
  else write2log(workchar,1,15);

  write2log(workchar,1,16);

  cr=areas;
  while (cr!=NULL)
  {
    lnkdesc=getlinkdesc(addr,((parea)(cr->data)));
    if (lnkdesc!=NULL)
    switch (lnkdesc->status)
    {
      case 0: write2log(workchar,1,44,((parea)(cr->data))->area);
              break;
      case 1: write2log(workchar,1,43,((parea)(cr->data))->area);
              break;
      case 2: write2log(workchar,1,88,((parea)(cr->data))->area);
              break;
    }

    cr=cr->next;
  }
}

void areainfo(pchar ara)
{
  parea cara;
  pcollect cr;
  plinkdesc lnkdesc;
  char tst1[128];

  cara=getarea(ara);
  write2log(workchar,1,17,ara);
  write2log(workchar,1,18,cara->path);
  write2log(workchar,1,11,cara->group);

  if (cara->desc!=NULL) write2log(workchar,1,19,cara->desc);

  write2log(workchar,1,20);

  cr=cara->links;
  while (cr!=NULL)
  {
    lnkdesc=(plinkdesc)(cr->data);
    addr2str(lnkdesc->link->link,tst1);

    if (lnkdesc!=NULL)
    switch (lnkdesc->status)
    {
      case 0: write2log(workchar,1,44,tst1);
              break;
      case 1: write2log(workchar,1,43,tst1);
              break;
      case 2: write2log(workchar,1,88,tst1);
              break;
    }

    cr=cr->next;
  }
}

#endif