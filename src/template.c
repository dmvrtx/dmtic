FILE *testtemplate(dword *strcut,dword *msgpart,FILE *f,plink lnk, pchar to_)
{
  char tst1[512];

  if ((*strcut)==config.msgsize)
  {
    debug2log('G',"Making new part of message");
    fputs("\n *** Continued on next page ***\n",f);
    myfclose(f);
    sendmessage(config.ansname,to_,"Request answer",lnk,"TEMPTXT.$$$",_PVT+_KS+_LOC);
    remove("TEMPTXT.$$$");

    f=myfopen("TEMPTXT.$$$","wt");
    if (f==NULL) return(f);
    fputc(13,f);
    fputs(" *** Continued from previous page ***\n",f);
    whl(++(*msgpart),tst1,10);
    strcat(tst1,"\n");
    insertstr(tst1," *** Part ",1);
    fputs(tst1,f);
    (*strcut)=0;
  }
  return(f);
}

void sendtemplate(pchar templ,plink lnk,pchar to_)
{
  FILE *f1,
       *f2,
       *f3;

  char tst1[512],
       tst2[512],
       tst3[512],
       tst4[60],
       tst5[128];

  dword echonum,
        subnum,
        kl;

  dword strcut=0;
  dword msgpart=1;

  pcollect cr;

  plinkdesc lnkdesc;

  if (templ==NULL) return;

  mychdir(selfpath);

  echonum=0;
  subnum=0;

  f1=myfopen(templ,"rt");
  if (f1==NULL) return;

  f2=myfopen("TEMPTXT.$$$","wt");
  if (f2==NULL)
  {
    myfclose(f1);
    return;
  }

  while (fgets(tst1,510,f1)!=NULL)
  {
    if (strcmp(tst1,">***<\n")==0)
    //
    // отсылаем список эх, на котоpые подписан линк
    //
    {
      debug2log('G',"Sending list of fileechoes link is subscribed to");
      fgets(tst1,510,f1);

      cr=areas;
      while (cr!=NULL)
      {
        lnkdesc=getlinkdesc(lnk->link,(parea)(cr->data));

        if (lnkdesc!=NULL)
        {
          strcpy(tst2,tst1);

          debug2log('G',"Area %s",((parea)(cr->data))->area);

          filltempl2("@A",((parea)(cr->data))->area,tst2);
          filltempl2("@D",((parea)(cr->data))->desc,tst2);
          echonum++;
          if (lnkdesc->status==1) filltempl2("@S","r ",tst2);
          if (lnkdesc->status==2) filltempl2("@S","w ",tst2);
          if (lnkdesc->status==0) filltempl2("@S","* ",tst2);
          subnum++;

          fputs(tst2,f2);

          ++strcut;
          f2=testtemplate(&strcut,&msgpart,f2,lnk,to_);
          if (f2==NULL)
          {
            myfclose(f1);
            return;
          }
        }
        cr=cr->next;
      }                                                 // while (cr!=NULL)
      continue;
    }

    if (strcmp(tst1,">---<\n")==0)
    //
    // отсылаем список эх, котоpые достyпны линкy и есть y нас
    //
    {
      fgets(tst1,510,f1);

      debug2log('G',"Sending list of fileechoes link can subscribe to");

      cr=areas;
      while (cr!=NULL)
      {
        if (checkgroup(((parea)(cr->data))->group,lnk->group))
        {
          strcpy(tst2,tst1);

          debug2log('G',"Area %s",((parea)(cr->data))->area);

          filltempl2("@A",((parea)(cr->data))->area,tst2);
          filltempl2("@D",((parea)(cr->data))->desc,tst2);
          echonum++;

          lnkdesc=getlinkdesc(lnk->link,((parea)(cr->data)));

          if (lnkdesc!=NULL)
          {
            if (lnkdesc->status==1) filltempl2("@S","r ",tst2);
            if (lnkdesc->status==2) filltempl2("@S","w ",tst2);
            if (lnkdesc->status==0) filltempl2("@S","* ",tst2);
            subnum++;
          }

          filltempl2("@S",NULL,tst2);
          fputs(tst2,f2);
          ++strcut;
          f2=testtemplate(&strcut,&msgpart,f2,lnk,to_);
          if (f2==NULL)
          {
            myfclose(f1);
            return;
          }
        }
        cr=cr->next;
      }                                                 // while (cr!=NULL)
      continue;
    }

    if (strcmp(tst1,">+++<\n")==0)
    //
    // отсылаем список эх, котоpые достyпны линкy с наших аплинков
    //
    {
      fgets(tst1,510,f1);

      debug2log('G',"Sending list of available fileechoes");

      cr=uplinks;
      if (cr==NULL) debug2log('G',"Sorry, dude. We have no uplinks");

      while (cr!=NULL)
      {
        debug2log('G',"Checking uplink");
        if ( (((puplink)(cr->data))->listfile!=NULL) &&
             (checkgroup(((puplink)(cr->data))->link->group,lnk->group)) &&
             (((puplink)(cr->data))->link!=lnk)
           )
        {
          debug2log('G',"Opening list file");

          f3=myfopen(((puplink)(cr->data))->listfile,"rt");
          if (f3==NULL)
          {
            cr=cr->next;
            continue;
          }

          addr2str(((puplink)(cr->data))->link->link,tst5);
          insertstr(tst5,"Available from ",1);

          strcpy(tst2,tst1);
          filltempl2("@A",NULL,tst2);
          filltempl2("@D",tst5,tst2);
          filltempl2("@S",NULL,tst2);
          fputs(tst2,f2);

          ++strcut;
          f2=testtemplate(&strcut,&msgpart,f2,lnk,to_);
          if (f2==NULL)
          {
            myfclose(f1);
            return;
          }

          while (fgets(tst3,510,f3)!=NULL)
          {

            if (tst3[strlen(tst3)-1]=='\n') tst3[strlen(tst3)-1]=0;
            strcpy(tst2,tst1);
            delfirstspace(tst3);
            kl=poschar(tst3,' ');

            tst5[0]=0;
            if (kl!=0xFFFF)
            {
              tst3[kl]=0;
              strcpy(tst5,tst3+kl+1);
              delfirstspace(tst5);
            }

            upcasestr(tst3);

            if (getarea(tst3)!=NULL) continue;

            debug2log('G',"Area %s",tst3);

            filltempl2("@A",tst3,tst2);
            filltempl2("@D",tst5,tst2);
            echonum++;
            filltempl2("@S",NULL,tst2);
            fputs(tst2,f2);

            ++strcut;
            f2=testtemplate(&strcut,&msgpart,f2,lnk,to_);
            if (f2==NULL)
            {
              myfclose(f1);
              return;
            }
          }
          myfclose(f3);
        }

        cr=cr->next;
      }                                                 // while (cr!=NULL)
      continue;
    }

    filltempl2("@STATION",config.station,tst1);

    addr2str(lnk->link,tst4);
    filltempl2("@LINK",tst4,tst1);
    filltempl2("@GROUP",lnk->group,tst1);
    filltempl2("@PASSWORD",lnk->password,tst1);
    if (lnk->active) filltempl2("@STATUS","Active",tst1);
    else filltempl2("@STATUS","Passive",tst1);
    whl(echonum,tst4,10);
    filltempl2("@ECHONUM",tst4,tst1);
    whl(subnum,tst4,10);
    filltempl2("@SUBNUM",tst4,tst1);
    fputs(tst1,f2);

    ++strcut;
    f2=testtemplate(&strcut,&msgpart,f2,lnk,to_);
    if (f2==NULL)
    {
      myfclose(f1);
      return;
    }
  }

  myfclose(f1);
  myfclose(f2);

  if (strcut)
  {
    sendmessage(config.ansname,to_,"Request answer",lnk,"TEMPTXT.$$$",_PVT+_KS+_LOC);
    remove("TEMPTXT.$$$");
  }
}