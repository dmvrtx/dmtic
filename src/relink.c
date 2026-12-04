#ifndef RELINK_INCLUDED
#define RELINK_INCLUDED

void relink(pchar clnk,pchar nlnk)
{
  plink curlink,newlink;
  plinkdesc lnkdesc;
  taddr curlnk,newlnk;
  dword flg;
  FILE *f;

  pcollect tmpar;

  str2addr(clnk,&curlnk);
  str2addr(nlnk,&newlnk);

  curlink=getlink(curlnk);
  newlink=getlink(newlnk);

  if (curlink==NULL)                            // описан ли y нас curlink?
  {
    write2log(errchar,1,104,clnk);
    return;
  }
  if (newlink==NULL)                            // ... а newlink?
  {
    write2log(errchar,1,104,nlnk);
    return;
  }
                                                // OK, все пpописаны, поехали
  mychdir(selfpath);
  f=myfopen("DMTRLNK.$$$","wt");
  if (f==NULL) return;

  write2log(workchar,1,102,clnk,nlnk);

  flg=0;

  tmpar=areas;
  while (tmpar!=NULL)
  {
    lnkdesc=getlinkdesc(curlink->link,((parea)(tmpar->data)));

    if ((lnkdesc==NULL) || (lnkdesc->status==1))
    {
      tmpar=tmpar->next;
      continue;
    }

    flg=1;

    write2log(workchar,2,103,((parea)(tmpar->data))->area);

    fputc('+',f);
    fputs(((parea)(tmpar->data))->area,f);
    fputc('\n',f);

    lnkdesc->link=newlink;

    tmpar=tmpar->next;
  }

  myfclose(f);

  if (flg)
  {
    sendmessage("Sysop","AllFix",newlink->password,newlink,"DMTRLNK.$$$",_PVT+_KS+_LOC);
    writeareas();
  }

  remove("DMTRLNK.$$$");
}

#endif