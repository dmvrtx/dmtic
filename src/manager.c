#ifndef MANAGER_INCLUDED
#define MANAGER_INCLUDED

dword statuschange,
      sendrep,  
      forreq,
      anycomand,
      added, removed;

void forwardreq(pchar aranam,plink lnk)
{
  dword kl,
        flgg;
  FILE *fp,
       *f2;
  char tst1[512],
       tst2[512],
       tst3[128],
       tst4[128];

  pcollect tupl;
  plink    cupl;
  parea    cara;

  if ((lnk->flags!=NULL) && (poschar(lnk->flags,'F')!=0xFFFF))
  {
    addr2str(lnk->link,tst1);
    write2log(errchar,2,94,tst1);
    return;
  }

  debug2log('H',"Gonna try to find uplinks with fileecho %s",aranam);

  tupl=uplinks;
  while (tupl!=NULL)
  {
    if( (checkgroup(((puplink)(tupl->data))->link->group,lnk->group)) &&
       (((puplink)(tupl->data))->listfile!=NULL))
    {

      flgg=0;
      cupl=((puplink)(tupl->data))->link;
      fp=myfopen(((puplink)(tupl->data))->listfile,"rt");

      while (fgets(tst1,250,fp)!=NULL)
      {
        if (tst1[strlen(tst1)-1]=='\n') tst1[strlen(tst1)-1]=0;
        delfirstspace(tst1);
        kl=poschar(tst1,' ');
        strcpy(tst2,tst1);
        if (kl!=0xFFFF) tst2[kl]=0;
        upcasestr(tst2);
        if (strcmp(tst2,aranam)==0)
        {
          mychdir(selfpath);
          f2=myfopen("TEMPSUBS.$$$","wt");
          fputc('+',f2);
          fputs(aranam,f2);
          fputc('\n',f2);
          myfclose(f2);

          addr2str(lnk->link,tst3);
          addr2str(cupl->link,tst4);
          write2log(workchar,1,72,aranam,tst3,tst4);
          sendmessage("Sysop",((puplink)(tupl->data))->robotname,cupl->password,cupl,"TEMPSUBS.$$$",_PVT+_KS+_LOC);
          newfecho(aranam,cupl->link,NULL);

          cara=getarea(aranam);
          if ((cara->flags!=NULL) && (config.forwardflags!=NULL)) free(cara->flags);
          if (config.forwardflags!=NULL)
            strmalcpy(&(cara->flags),config.forwardflags);

          statuschange=1;
          forreq=1;
          flgg=1;

          break;
        }
      }
      if (flgg) break;
      myfclose(fp);
    }

    tupl=tupl->next;
  }
}

void subscribe(pchar aranam,plink lnk,FILE *f)
{
   dword lk,fre,arf;
   pcollect cr;
   parea cara;
   plinkdesc lnkdesc;
   char  tst1[128];

   debug2log('H',"Someone wants to subscribe to %s",aranam);

   anycomand=1;

   lk=poschar(aranam,'*');

   if (lk!=0xFFFF)
   {
     cr=areas;
     arf=0;
     while (cr!=NULL)
     {
       if ((strncmp(((parea)(cr->data))->area,aranam,lk)==0)
           || (aranam[1]=='*'))
       {
         debug2log('H',"Found area %s. Subscribing",((parea)(cr->data))->area);
         subscribe(((parea)(cr->data))->area,lnk,f);
         arf=1;
       }

       cr=cr->next;
     }

     if (arf==0)
     {
       write2log(errchar,2,91,aranam);
       fprintf(f,"There are no areas matching this criteria: %s\n",aranam);
       sendrep=1;
     }
     return;
   }

   debug2log('H',"Checking blacklist");
   cr=blacklist;
   while (cr!=NULL)
   {
     if (maskcmp(aranam,(pchar)(cr->data))==0)
     {
       write2log(errchar,2,90,aranam);
       fprintf(f,"Filearea %s is blacklisted\n",aranam);
       sendrep=1;
       return;
     }
     cr=cr->next;
   }

   debug2log('H',"Looking for an area");
   fre=0;
   cara=getarea(aranam);
   if (cara==NULL)
   {
     debug2log('H',"Area not found. Trying to make a forward request");
     fre=1;
     forwardreq(aranam,lnk);
   }

   debug2log('H',"Checking after forward request try");
   cara=getarea(aranam);
   if (cara==NULL)
   {
     write2log(errchar,2,91,aranam);
     fprintf(f,"Filearea %s not found\n",aranam);
     sendrep=1;
     return;
   }


   if (cara->readsec>lnk->security) return;

   if (checkgroup(cara->group,lnk->group)==0) return;

   lnkdesc=getlinkdesc(lnk->link,cara);

   if ((lnkdesc!=NULL) && (fre)) {fprintf(f,"Added: %s\n",aranam); sendrep=1; added+=1;}

   if (lnkdesc==NULL)
   {
     addr2str(lnk->link,tst1);
     write2log(manchar,1,57,tst1,aranam);
     fprintf(f,"Added: %s\n",aranam);
     sendrep=1;
     added+=1;

     statuschange=1;

     lnkdesc=malloc(sizeof(linkdesc));
     lnkdesc->link=lnk;
     lnkdesc->status=0;
     if (cara->writesec>lnk->security) lnkdesc->status=1;

     if (cara->links==NULL) newcollect(&(cara->links),lnkdesc);
     else addcollect2end(cara->links,lnkdesc);
   }
}

void unscribe(pchar aranam,plink lnk,FILE *frp)
{
   dword lk, arf,
         flg;

   pcollect cr,cr2;
   parea cara;
   plinkdesc lnkdesc;
   char  tst1[128];
   plink cupl;

   FILE  *f;

   if ((aranam[0]=='-') && (aranam[1]=='-')) return;

   anycomand=1;

   debug2log('H',"Someone wants to unscribe from %s",aranam);

   lk=posstr(aranam,"*");
   if (lk!=0xFFFF)
   {
     cr=areas;
     arf=0;
     while (cr!=NULL)
     {
       if ((strncmp(((parea)(cr->data))->area,aranam,lk)==0)
           || (aranam[1]=='*'))
       { debug2log('H',"Found area %s. Unscribing",((parea)(cr->data))->area);
       unscribe(((parea)(cr->data))->area,lnk,frp); arf=1;}
       cr=cr->next;
     }
     if (arf==0)
     {
       write2log(errchar,2,91,aranam);
       fprintf(frp,"There are no areas matching this criteria: %s\n",aranam);
       sendrep=1;
     }
     return;
   }

   cara=getarea(aranam);
   if (cara==NULL)
   {
     write2log(errchar,2,91,aranam);
     fprintf(frp,"Filearea %s not found\n",aranam);
     sendrep=1;
     return;
   }

   if ((cara->flags!=NULL) && (poschar(cara->flags,'U')!=0xFFFF)) return;

   lnkdesc=getlinkdesc(lnk->link,cara);

   if (lnkdesc==NULL) return;

   addr2str(lnk->link,tst1);
   write2log(manchar,1,58,tst1,aranam);
   fprintf(frp,"Removed: %s\n",aranam);
   sendrep=1;
   removed+=1;

   statuschange=1;

   cr=cara->links;

   debug2log('H',"Deleting link from links chain");

   if (((plinkdesc)(cr->data))->link==lnk)
   {
     cara->links=cara->links->next;
     free(cr->data);
     free(cr);
     cr=NULL;
   }

   while (cr!=NULL)
   {
     if (((plinkdesc)(cr->next->data))->link==lnk)
     {
       cr2=cr->next;
       cr->next=cr2->next;
       free(cr2->data);
       free(cr2);
       break;
     }
     cr=cr->next;
   }

   if (config.killpth==0) return;

   // Если эха Passthrough и y нее только один линк (аплинк?), то отпишемся
   // от нее
   if (((cara->flags!=NULL) && (poschar(cara->flags,'P')!=0xFFFF)) &&
        (cara->links->next==NULL))
   {
      cr=uplinks;
      flg=1;
      while (cr!=NULL)
      {
        if (((puplink)(cr->data))->link==((plinkdesc)(cara->links->data))->link)
        {
          flg=0;
          cupl=((puplink)(cr->data))->link;
        }
        cr=cr->next;
      }

      if (flg) return;

      write2log(manchar,2,92,cara->area);

      mychdir(selfpath);
      f=myfopen("TEMPSUBS.$$$","wt");
      fputc('-',f);
      fputs(cara->area,f);
      fputc('\n',f);
      myfclose(f);

      sendmessage("Sysop",((puplink)(cr->data))->robotname,cupl->password,cupl,"TEMPSUBS.$$$",_PVT+_KS+_LOC);

      // Удалим и самy файлэхy
      write2log(manchar,2,93,cara->area);
      if (areas->data==cara)
      {
        clearcollect(areas,freearea);
        areas=NULL;
        return;
      }
      cr=areas;
      while (cr!=NULL)
      {
        if (((parea)(cr->next->data))==cara)
        {
          freearea(cr->next->data);
          cr2=cr->next;
          cr->next=cr->next->next;
          free(cr2);
        }
        cr=cr->next;
      }
   }
}

void sendinfo(pchar pars,plink lnk,pchar to_)
{
   char tst1[512],
        tst2[512],
        tst3[512];
   dword lk;
   ptempl ctmpl;
   pcollect cr;

   addr2str(lnk->link,tst1);
   write2log(manchar,1,59,pars,tst1);

   if (strcmp(pars,"PAUSE")==0)
   {
     lnk->active=0;
     write2log(manchar,1,62,tst1);
     writelinks();
     anycomand=1;
   }

   if (strcmp(pars,"RESUME")==0)
   {
     lnk->active=1;
     write2log(manchar,1,63,tst1);
     writelinks();
     anycomand=1;
   }

   lk=poschar(pars,' ');

   tst1[0]=0;
   tst2[0]=0;

   debug2log('H',"Retrieving parametres");

   if (lk!=0xFFFF)
   {
     strncpy(tst1,pars,lk);
     tst1[lk]=0;
     strcpy(tst2,pars+lk+1);
     delfirstspace(tst2);
   }
   else strcpy(tst1,pars);

   debug2log('H',"Looking for a template %s",tst1);
   cr=templates;
   while (cr!=NULL)
   {
     if (stricmp(tst1,((ptempl)(cr->data))->keyword)==0)
     {
       anycomand=1;
       ctmpl=((ptempl)(cr->data));
       if (ctmpl->cmd!=NULL)
       {
         strcpy(tst3,ctmpl->cmd);
         strcat(tst3," ");
         strcat(tst3,tst2);

         write2log(workchar,2,61,tst3);

         #ifdef __DOS__
         __djgpp_exception_toggle();
         #endif
         system(tst3);
         #ifdef __DOS__
         __djgpp_exception_toggle();
         #endif

       }
       if (ctmpl->template!=NULL) sendtemplate(ctmpl->template,lnk,to_);
     }
     cr=cr->next;
   }
}

void manager()
{
  struct find_t dirinfo;

  dword rc,lk,glstch,spt;

  msgread mr;

  char tst1[512];
  char repname[256];

  pcollect cr;
  plink    lnk;

  FILE *report;

  mychdir(config.netmail);
  glstch=0;

  #ifndef _MSC_VER
  rc=_dos_findfirst("*.MSG",_A_NORMAL,&dirinfo);
  #else
  rc=_findfirst("*.MSG",&dirinfo);
  #endif

  while (!rc)
  {
    if (((dirinfo.attrib & _A_NORMAL)!=_A_NORMAL) ||
        ((dirinfo.attrib & _A_SUBDIR)==_A_SUBDIR))
    {
      #ifdef _MSC_VER
      rc=_findnext(rc,&dirinfo);
      #else
      rc=_dos_findnext(&dirinfo);

      #endif
      continue;
    }

    write2log(manchar,5,60,dirinfo.name);

    if (readmsg(dirinfo.name,&mr))
    {
      #ifdef _MSC_VER
      rc=_findnext(rc,&dirinfo);
      #else
      rc=_dos_findnext(&dirinfo);
      #endif
      continue;
    }
    // Это письмо к нам?
    lk=1;
    cr=config.address;
    while (cr!=NULL)
    {
      if (cmpaddr(mr.destaddr,*((paddr)(cr->data)))) lk=0;
      cr=cr->next;
    }

    if (lk) 
    {
      write2log(errchar,5,98);
      #ifdef _MSC_VER
      rc=_findnext(rc,&dirinfo);
      #else
      rc=_dos_findnext(&dirinfo);
      #endif
      continue;
    }

    // А письмо слyчаем не от pобота?
    strcpy(tst1,mr.from);
    upcasestr(tst1);
    if ((mr.from[0]!=0) && (posstr(config.robotnames,tst1)!=0xFFFF))
    {
      write2log(errchar,5,95);
      #ifdef _MSC_VER
      rc=_findnext(rc,&dirinfo);
      #else
      rc=_dos_findnext(&dirinfo);
      #endif
      continue;
    }

    // А линк y нас пpописан?
    lnk=getlink(mr.origaddr);
    if (lnk==NULL)
    {
      write2log(errchar,5,99);
      #ifdef _MSC_VER
      rc=_findnext(rc,&dirinfo);
      #else
      rc=_dos_findnext(&dirinfo);
      #endif
      continue;
    }

    // А писал он к DM Tic'y?
    upcasestr(mr.dest);
    if ((mr.dest[0]==0) || (posstr(config.robotnames,mr.dest)==0xFFFF))
    {
      write2log(errchar,5,100);
      #ifdef _MSC_VER
      rc=_findnext(rc,&dirinfo);
      #else
      rc=_dos_findnext(&dirinfo);
      #endif
      continue;
    }

    // А паpоль веpный?
    upcasestr(mr.subj);
    if (strcmp(lnk->password,mr.subj)!=0)
    {
      addr2str(lnk->link,tst1);
      write2log(errchar,1,55,tst1);
      sendtemplate(config.badpwd,lnk,mr.from);

      mychdir(config.netmail);
      remove(dirinfo.name);

      #ifdef _MSC_VER
      rc=_findnext(rc,&dirinfo);
      #else
      rc=_dos_findnext(&dirinfo);
      #endif
      continue;
    }

    statuschange=0;
    anycomand=0;
    forreq=0;
    sendrep=0;
    added=0;
    removed=0;

    addr2str(lnk->link,tst1);

    write2log(manchar,1,56,tst1);

    strcpy(repname,selfpath);
    strcat(repname,"REPORT.$$$");

    report=myfopen(repname,"wt");

    // Обpаботка текста письма
    cr=mr.msgtext;
    while (cr!=NULL)
    {
      strcpy(tst1,(pchar)(cr->data));

      debug2log('H',"Analyzing line %s",tst1);

      delfirstspace(tst1);
      upcasestr(tst1);

      spt=poschar(tst1,' ');
      if ((spt!=0xFFFF) && ((tst1[0]=='+') || (tst1[0]=='-')))
         tst1[spt]=0;

      switch (tst1[0])
      {
        case '+':subscribe(tst1+1,lnk,report);
                 break;
        case '-':unscribe(tst1+1,lnk,report);
                 break;
        case '%':sendinfo(tst1+1,lnk,mr.from);
                 break;
        default :break;
      }

      if (tst1[0]==config.mansymb) sendinfo(tst1+1,lnk,mr.from);

      cr=cr->next;
    }

    debug2log('H',"Clearing message text buffer");
    clearcollect(mr.msgtext,free);

    fprintf(report,"\n %d fileecho(s) added\n %d fileecho(s) removed\n",added,removed);

    myfclose(report);

    if (sendrep)
      sendmessage(config.ansname,mr.from,"Status changes",lnk,repname,_PVT+_KS+_LOC);

    if (statuschange)
    {
      if (config.arealist!=NULL) sendtemplate(config.arealist,lnk,mr.from);
      glstch=1;
    }
    remove(repname);
    if (!anycomand) sendtemplate(config.helppath,lnk,mr.from);
    if (forreq) sendtemplate(config.forwardtpl,lnk,mr.from);

    mychdir(config.netmail);

    if (config.keepmsg)
    {
      copyfile(dirinfo.name,selfpath);
      mychdir(selfpath);
      nextmsgname(config.keepmsg,tst1);
      rename(dirinfo.name,tst1);
      copyfile(tst1,config.keepmsg);
      remove(tst1);
    }

    mychdir(config.netmail);
    remove(dirinfo.name);
    #ifdef _MSC_VER
    rc=_findnext(rc,&dirinfo);
    #else
    rc=_dos_findnext(&dirinfo);
    #endif
  }
  #ifdef _MSC_VER
  _findclose(rc);
  #else
  #if defined(__OS2__) || defined(__NT__) || defined(DMTIC_POSIX)
  _dos_findclose(&dirinfo);
  #endif
  #endif

  if (glstch) writeareas();
}

void hand(unsigned int narg, char *argv[])
{
  dword lpop;
  taddr tmpad;
  char tst1[64];

  plink lnk;
  char repname[256];
  FILE *report;

  if (narg<3) return;

  str2addr(argv[2],&tmpad);
  lnk=getlink(tmpad);
  if (lnk==NULL) return;

  addr2str(lnk->link,tst1);
  write2log(workchar,1,69,tst1);

  statuschange=0;
  anycomand=0;
  forreq=0;
  sendrep=0;
  added=0;
  removed=0;

  strcpy(repname,selfpath);
  strcat(repname,"REPORT.$$$");
  report=myfopen(repname,"wt");

  for (lpop=3;lpop<narg;lpop++)
  {
    strcpy(tst1,argv[lpop]);
    upcasestr(tst1);

    switch (tst1[0])
    {
      case '+':subscribe(tst1+1,lnk,report);
               break;
      case '-':unscribe(tst1+1,lnk,report);
               break;
      case '%':sendinfo(tst1+1,lnk,"Sysop");
               break;
      default :break;
    }

    if (tst1[0]==config.mansymb) sendinfo(tst1+1,lnk,"Sysop");
  }

  fprintf(report,"\n %d fileecho(s) added\n %d fileecho(s) removed\n",added,removed);

  myfclose(report);

  if (sendrep)
    sendmessage(config.ansname,"Sysop","Status changes",lnk,repname,_PVT+_KS+_LOC);

  if (statuschange)
  {
    if (config.arealist!=NULL) sendtemplate(config.arealist,lnk,"Sysop");
    writeareas();
  }
  remove(repname);
  if (!anycomand) sendtemplate(config.helppath,lnk,"Sysop");
  if (forreq) sendtemplate(config.forwardtpl,lnk,"Sysop");
}

#endif