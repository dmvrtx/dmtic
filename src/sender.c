
// Послать файл чеpез Binkley-Style OutBound
// fmode 0-Normal 1-Kill/Sent
void sendbinkfile(pchar fname,plink lnk,dword fmode)
{
  char tst1[512],
       tst2[512];
  FILE *fp;

  debug2log('E',"Sending %s through binkley-style outbound",fname);

  createbinkpath(lnk->link,tst1);
  strcpy(tst2,tst1);

  if (lnk->hold) strcat(tst1,".HLO");
  else strcat(tst1,".DLO");

  fp=myfopen(tst1,"at");
  if (fp!=NULL)
  {
    if (fmode) fputc('^',fp);
    fputs(fname,fp);
    fputc('\n',fp);
    myfclose(fp);
  }
  else
  {
    // А файлик то не откpылся, ха-ха-ха...
    // My friend has a girlfriend and he hates that bitch
    // He tells me every day
    //
    //                       (c) Offspring "Why don't you get any job?"
    //
    write2log(errchar,3,83,tst1);
    strcat(tst2,".DMT");
    fp=fopen(tst2,"at");
    if (fp!=NULL)
    {
      if (fmode) fputc('^',fp);
      fputs(fname,fp);
      fputc('\n',fp);
      myfclose(fp);
      lnk->hasdelayed=1;
    }
  }
}

void sendboxfile(pchar fname,plink lnk,dword fmode)
{
  char tst1[512],
       tst2[512],
       tst3[512];

  debug2log('E',"Sending %s through fileboxes");

  strcpy(tst1,config.outbound);

  debug2log('E',"Generating filebox path");

  whl(lnk->link.zone,tst2,32);
  padleft(tst2,'0',2);
  strcat(tst1,tst2);

  whl(lnk->link.net,tst2,32);
  padleft(tst2,'0',3);
  strcat(tst1,tst2);

  whl(lnk->link.node,tst2,32);
  padleft(tst2,'0',3);
  strcat(tst1,tst2);
  strcat(tst1,".");

  if (lnk->link.point!=0)
  {
    whl(lnk->link.point,tst2,32);
    padleft(tst2,'0',2);
    strcat(tst1,tst2);
  } else strcat(tst1,"00");

  if (lnk->hold) strcat(tst1,"H");
  strcat(tst1,"/");

  debug2log('E',"The path is %s",tst1);

  createdirs(tst1);

  tst2[0]=0;
  getonlydir(fname,tst2);
  if (tst2[0]!=0)
  {
    mychdir(tst2);
    strcpy(tst3,fname+strlen(tst2));
  }
  else strcpy(tst3,fname);

  if ( (!copyfile(tst3,tst1)) && (fmode)) remove(tst3);
}

void sendlongboxfile(pchar fname,plink lnk,dword fmode)
{
  char tst1[512],
       tst2[512],
       tst3[512];

  debug2log('E',"Sending %s through fileboxes");

  strcpy(tst1,config.outbound);

  debug2log('E',"Generating filebox path");

  whl(lnk->link.zone,tst2,10);
  strcat(tst1,tst2);
  strcat(tst1,".");

  whl(lnk->link.net,tst2,10);
  strcat(tst1,tst2);
  strcat(tst1,".");

  whl(lnk->link.node,tst2,10);
  strcat(tst1,tst2);
  strcat(tst1,".");

  whl(lnk->link.point,tst2,10);
  strcat(tst1,tst2);

  if (lnk->hold) strcat(tst1,".H");

  strcat(tst1,"/");
  createdirs(tst1);

  debug2log('E',"The path is %s",tst1);

  getonlydir(fname,tst2);
  if (tst2[0]!=0)
  {
    mychdir(tst2);
    strcpy(tst3,fname+strlen(tst2));
  }
  else strcpy(tst3,fname);

  if ( (!copyfile(tst3,tst1)) && (fmode)) remove(tst3);
}

void sendamafile(pchar fname,plink lnk,dword fmode)
{
  pchar tst1,
       tst2,
       tst3;
  char tflg[100];
  msgrec mr;

  debug2log('E',"Sending %s through ArcMail-Attach");

  debug2log('E',"Allocating memory");
  tst1=malloc(256);
  tst2=malloc(256);
  tst3=malloc(256);

  tst3[0]=0;

  debug2log('E',"Generating tearline");

  strcpy(tst1,"--- DM Tic ");
  strcat(tst1,vernum);
  strcat(tst1," (");
  strcat(tst1,osver);
  strcat(tst1,")");

  strcpy(tst2,config.origin);

  debug2log('E',"Filling other message fields");

  mr.origaddress=lnk->useaka;
  mr.destaddress=lnk->link;

  strmalcpy(&(mr.from),config.ansname);
  strmalcpy(&(mr.to_),"Sysop");

  mr.subj=fname;

  tflg[0]=0;

  if ((lnk->flags!=NULL) && (poschar(lnk->flags,'D')!=0xFFFF)) strcpy(tflg,"DIR");

  if (fmode) strcat(tflg,"KFS");
  mr.flagstring=NULL;

  if (tflg[0]) strmalcpy(&(mr.flagstring),tflg);

  mr.tearline=tst1;
  mr.origin=tst2;

  strmalcpy(&(mr.pid),tst1+4);

  mr.attribute=_PVT+_KS+_LOC+_ATT;
  if (lnk->hold) mr.attribute+=_HLD;

  nextmsgname(config.outmail,tst3);
  insertstr(tst3,config.outmail,1);
  createmessage(mr,0,NULL,tst3);

  free(mr.from);
  free(mr.to_);
  free(mr.flagstring);
  free(mr.pid);

  free(tst1);
  free(tst2);
  free(tst3);
}

// Отпpавка файла, с выбоpом метода отпpавки
void sendfile(pchar fname,plink lnk,dword fmode)
{
  char tst[128];

  addr2str(lnk->link,tst);
  write2log(workchar,1,49,fname+getonlyfile(fname),tst);

  switch (config.outboundstyle)
  {
    case bink      : sendbinkfile(fname,lnk,fmode);
                     break;
    case ama       : sendamafile(fname,lnk,fmode);
                     break;
    case fileboxes : sendboxfile(fname,lnk,fmode);
                     break;
    case longfileboxes : sendlongboxfile(fname,lnk,fmode);
                     break;
  }
}

// Отпpавка TIC'ов
void sendtics()
{
  char tname[256],
       tst1[256],tst2[256];
  pchar tempstring;
  pcollect tmptc,
           tmpar,
           lnks,
           tmpln;
  parea    tmar;

  tmpar=areas;
  while (tmpar!=NULL)
  {
    tmar=((parea)(tmpar->data));
    tmptc=tmar->tics;
    while (tmptc!=NULL)
    {
      if (((pticrec)(tmptc->data))->bad!=good)
      {
        tmptc=tmptc->next;
        continue;
      }

      lnks=NULL;

      debug2log('E',"Looking for links to receive %s",((pticrec)(tmptc->data))->filename);

      // Выясним, каким линкам надо послать файл
      tmpln=tmar->links;
      while (tmpln!=NULL)
      {
        if ((!checkaddrexist(((pticrec)(tmptc->data))->seenby,
                             ((plinkdesc)(tmpln->data))->link->link)) &&
            (((plinkdesc)(tmpln->data))->link->active) &&
            (((plinkdesc)(tmpln->data))->status!=2) &&
            (!cmpaddr(((pticrec)(tmptc->data))->from,
                      ((plinkdesc)(tmpln->data))->link->link)  ) &&
              ( (((plinkdesc)(tmpln->data))->link->flags==NULL) ||
                (poschar(((plinkdesc)(tmpln->data))->link->flags,'W')==0xFFFF)
              )
            )
        {
          if (lnks==NULL) newcollect(&lnks,((plinkdesc)(tmpln->data))->link);
          else addcollect2end(lnks,((plinkdesc)(tmpln->data))->link);
          addr2str(((plinkdesc)(tmpln->data))->link->link,tst1);
          strmalcpy(&tempstring,tst1);
          addcollect2end(((pticrec)(tmptc->data))->seenby,tempstring);
        }
        tmpln=tmpln->next;
      }                                                 // while (tmpln!=NULL)

      getticpath((pticrec)(tmptc->data),tst1);
      if (((pticrec)(tmptc->data))->hatchname!=NULL)
        getonlydir(((pticrec)(tmptc->data))->hatchname,tst1);

      strcpy(tname,tst1);
      strcat(tname,((pticrec)(tmptc->data))->filename);

      if ((config.queuepath!=NULL) && ((config.outboundstyle==ama) ||
          (config.outboundstyle==bink)) && (lnks!=NULL))
      {
        if ((tmar->flags==NULL) || (poschar(tmar->flags,'P')==0xFFFF))
        {
          getonlydir(tst1,tst2);
          mychdir(tst2);
          copyfile(((pticrec)(tmptc->data))->filename,config.queuepath);
        }
        strcpy(tname,config.queuepath);
        strcat(tname,((pticrec)(tmptc->data))->filename);
      }

      // Пошлем файл этим линкам
      debug2log('E',"Sending file to links");
      tmpln=lnks;
      while (tmpln!=NULL)
      {
        sendfile(tname,(plink)(tmpln->data),0);

        mychdir(config.outtics);
        newticname(tst1);
        createtic(tst1,(pticrec)(tmptc->data),(plink)(tmpln->data));
        insertstr(tst1,config.outtics,1);
        sendfile(tst1,(plink)(tmpln->data),1);

        tmpln=tmpln->next;
      }                                                 // while (tmpln!=NULL)

      clearcollect(lnks,fakefree);

      tmptc=tmptc->next;
    }                                                   // while (tmptc!=NULL)

    tmpar=tmpar->next;
  }                                                     // while (tmpar!=NULL)

  writedelayedattach();
}