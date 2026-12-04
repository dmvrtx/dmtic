#ifndef OLDCHECK_INCLUDED
#define OLDCHECK_INCLUDED

struct ticrrc {
                pchar ticname,filename,area,magic;
                taddr link;
                struct stat tms;
              };

typedef struct ticrrc *pticrrc;

pcollect ticsrec;

pcollect killnams,delnams,tcr;

void freeticrrc(void *data)
{
  struct ticrrc *trrc;
  trrc=(struct ticrrc *)(data);
  free(trrc->ticname);
  free(trrc->filename);
  free(trrc->area);
  free(trrc->magic);
  free(trrc);
}

// Создаем список yбиваемых файлов для линка
void makekilllist(taddr lnk)
{
  char tst1[512];
  pchar tempstr;

  pcollect cr;

  killnams=NULL;
  delnams=NULL;

  debug2log('J',"Creating Kill List");

  mychdir(config.outtics);

  cr=ticsrec;
  while (cr!=NULL)
  {
    if (cmpaddr(((pticrrc)(cr->data))->link,lnk)==0)
    {
      strcpy(tst1,config.outtics);
      strcat(tst1,((pticrrc)(cr->data))->ticname);
      upcasestr(tst1);
      strmalcpy(&tempstr,tst1);
      if (killnams==NULL) newcollect(&killnams,tempstr);
      else addcollect2end(killnams,tempstr);

      getticpath2(((pticrrc)(cr->data))->filename,((pticrrc)(cr->data))->magic,
                  ((pticrrc)(cr->data))->area,tst1);
      strcat(tst1,((pticrrc)(cr->data))->filename);

      debug2log('J',"File %s added to list",tst1);

      strmalcpy(&tempstr,tst1);
      addcollect2end(killnams,tempstr);

      _dos_setfileattr(((pticrrc)(cr->data))->ticname,_A_NORMAL);

      remove(((pticrrc)(cr->data))->ticname);
    }

    cr=cr->next;
  }
}

void killamafiles(taddr lnk)
{
  msgread mr;
  struct find_t dirinf;
  dword rc;
  pchar tempstr;

  mychdir(config.outmail);
  delnams=NULL;

  debug2log('J',"Gonna kill some ArcMail-Attach files");

  #ifndef _MSC_VER
  rc=_dos_findfirst("*.MSG",_A_NORMAL,&dirinf);
  #else
  rc=_findfirst("*.MSG",&dirinf);
  #endif
  while (!rc)
  {
    if ((readmsg(dirinf.name,&mr)) || (dirinf.attrib!=_A_NORMAL))
    {
      #ifdef _MSC_VER
      rc=_findnext(rc,&dirinf);
      #else
      rc=_dos_findnext(&dirinf);
      #endif
      continue;
    }

    upcasestr(mr.subj);
    if ((checkstrexist(killnams,mr.subj)) && (cmpaddr(lnk,mr.destaddr)))
    {
      strmalcpy(&tempstr,dirinf.name);
      debug2log('J',"File %s will be killed",dirinf.name);
      if (delnams==NULL) newcollect(&delnams,tempstr);
      else addcollect2end(delnams,tempstr);
    }

    clearcollect(mr.msgtext,free);

    #ifdef _MSC_VER
    rc=_findnext(rc,&dirinf);
    #else
    rc=_dos_findnext(&dirinf);
    #endif
  }
  #ifdef _MSC_VER
  _findclose(rc);
  #else
  #if defined(__OS2__) || defined(__NT__) || defined(DMTIC_POSIX)
  _dos_findclose(&dirinf);
  #endif
  #endif

  while (delnams!=NULL)
  {
    tcr=delnams->next;
    _dos_setfileattr((pchar)(delnams->data),_A_NORMAL);
    remove((pchar)(delnams->data));
    write2log(workchar,2,65,(pchar)(delnams->data));
    free(delnams->data);
    free(delnams);
    delnams=tcr;
  }
  delnams=NULL;
}

void killbinkfiles(taddr lnnk)
{
  char tst1[512],
       tst2[512];
  plink lnk;
  FILE *f1,
       *f2;
  pchar tm1;

  lnk=getlink(lnnk);

  debug2log('J',"Killing attaches from Binkley-Style Outbound");

  createbinkpath(lnnk,tst1);
  if (lnk->hold) strcat(tst1,".HLO");
  else strcat(tst1,".DLO");

  f1=myfopen(tst1,"rt");
  if (f1==NULL) return;

  f2=myfopen("DMKATT.$$$","wt");

  while(fgets(tst2,256,f1)!=NULL)
  {
    if (tst2[strlen(tst2)-1]=='\n') tst2[strlen(tst2)-1]=0;
    tm1=tst2;
    if (tst2[0]=='^') tm1=tst2+1;
    if (!checkstrexist(killnams,tm1))
    {
      fputs(tst2,f2);
      fputc('\n',f2);
    }
  }

  myfclose(f1);
  myfclose(f2);

  rename("DMKATT.$$$",tst1);
}

// Пеpеводим линка в Passive 0 -yдачно
int makepasslink(plink lnk)
{
  char tst[60];
  pcollect cr;

  if (lnk==NULL) return(1);

  if (lnk->active==0) return(0);

  debug2log('J',"Some link will become passive");

  cr=uplinks;
  while (cr!=NULL)
  {
    //
    // Если линк оказался вдpyг...
    // И не линк он, не баг, а аплинк...
    //                   В. Высоцкий. Из неизданного
    //
    if (cmpaddr(((puplink)(cr->data))->link->link,lnk->link))
    {
      debug2log('J',"STOP!!! He's an uplink. Fucking genius");
      return(2);
    }
    cr=cr->next;
  }

  addr2str(lnk->link,tst);

  write2log(workchar,1,67,tst);
  lnk->active=0;
  writelinks();

  if (config.passivetpl!=NULL) sendtemplate(config.passivetpl,lnk,"Sysop");

  return(0);
}

void checkfilebox(pchar path)
{
  struct find_t dirinfo;
  struct stat ts;
  time_t x;
  dword rc, flg;
  pticrec ttic;
  char tst1[256];
  pchar tempstr;

  time(&x);

  delnams=NULL;
  flg=0;

  write2log(workchar,4,101,path);

  strcpy(tst1,path);
  strcat(tst1,"*.TIC");

  #ifndef _MSC_VER
  rc=_dos_findfirst(tst1,_A_NORMAL,&dirinfo);
  #else
  rc=_findfirst(tst1,&dirinfo);
  #endif
  while (!rc)
  {
    strcpy(tst1,path);
    strcat(tst1,dirinfo.name);

    stat(tst1,&ts);

    if ( ((x - ts.st_ctime)/secsperday) >= config.oldage)
    {
      // Hашли стаpый TIC

      debug2log('J',"An old TIC-file found. He's name is %s",dirinfo.name);

      ttic=malloc(sizeof(struct ticrec));

      if (readtic(tst1,ttic))
      {
        freetic(ttic);
        #ifdef _MSC_VER
        rc=_findnext(rc,&dirinfo);
        #else
        rc=_dos_findnext(&dirinfo);
        #endif
        continue;
      }

      write2log(workchar,3,105,ttic->ticname);

      dword result=makepasslink(getlink(ttic->to_));
      freetic(ttic);
      if (result==2)
      {
        #ifndef _MSC_VER
        _dos_findclose(&dirinfo);
        #endif
        return;
      }
      flg=1;
      break;
    }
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

  if ((config.autokill) && (flg))
  {
    strcpy(tst1,path);
    strcat(tst1,"*.TIC");

    debug2log('J',"Killing fileecho files from filebox");

    #ifndef _MSC_VER
    rc=_dos_findfirst(tst1,_A_NORMAL,&dirinfo);
    #else
    rc=_findfirst(tst1,&dirinfo);
    #endif
    while(!rc)
    {
      strcpy(tst1,path);
      strcat(tst1,dirinfo.name);


      ttic=malloc(sizeof(struct ticrec));
      if (readtic(tst1,ttic))
      {
        freetic(ttic);
        #ifdef _MSC_VER
        rc=_findnext(rc,&dirinfo);
        #else
        rc=_dos_findnext(&dirinfo);
        #endif
        continue;
      }

      debug2log('J',"  Killing: %s",dirinfo.name);
      debug2log('J',"  Killing: %s",ttic->filename);

      strmalcpy(&tempstr,tst1);
      if (delnams==NULL) newcollect(&delnams,tempstr);
      else addcollect2end(delnams,tempstr);

      strcpy(tst1,path);
      strcat(tst1,ttic->filename);
      strmalcpy(&tempstr,tst1);
      addcollect2end(delnams,tempstr);
      freetic(ttic);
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
  }

  while (delnams!=NULL)
  {
    tcr=delnams->next;
    remove((pchar)(delnams->data));
    write2log(workchar,2,65,(pchar)(delnams->data));
    free(delnams->data);
    free(delnams);
    delnams=tcr;
  }
  delnams=NULL;
}

void oldcheck()
{
  struct find_t dirinfo;
  struct stat ts;
  time_t x;
  dword rc;
  pticrec ttic;
  pticrrc trrc;
  pcollect cr;
  char tst1[256];

  if (config.oldage==0) return;

  ticsrec=NULL;

  time(&x);

  write2log(workchar,1,68);

  if ((config.outboundstyle==bink) || (config.outboundstyle==ama))
  {
    // Тип OutBound'а - Bink или Ama
    mychdir(config.outtics);
    ticsrec=NULL;

    #ifndef _MSC_VER
    rc=_dos_findfirst("*.TIC",_A_NORMAL,&dirinfo);
    #else
    rc=_findfirst("*.TIC",&dirinfo);
    #endif
    while (!rc)
    {
      stat(dirinfo.name,&ts);
      ttic=malloc(sizeof(struct ticrec));

      if (readtic(dirinfo.name,ttic))
      {
        freetic(ttic);
        #ifdef _MSC_VER
        rc=_findnext(rc,&dirinfo);
        #else
        rc=_dos_findnext(&dirinfo);
        #endif
        continue;
      }

      trrc=malloc(sizeof(struct ticrrc));
      strmalcpy(&(trrc->ticname),dirinfo.name);
      upcasestr(trrc->ticname);

      strmalcpy(&(trrc->filename),ttic->filename);
      trrc->link=ttic->to_;
      if (ttic->magic==NULL) trrc->magic=NULL;
      else strmalcpy(&(trrc->magic),ttic->magic);

      strmalcpy(&(trrc->area),ttic->area);
      trrc->tms=ts;
      freetic(ttic);

      if (ticsrec==NULL) newcollect(&ticsrec,trrc);
      else addcollect2end(ticsrec,trrc);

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

    cr=ticsrec;
    while (cr!=NULL)
    {
      if ( ((x - ((pticrrc)(cr->data))->tms.st_ctime)/secsperday) >= config.oldage)
      {

        write2log(workchar,3,105,((pticrrc)(cr->data))->ticname);

        if (makepasslink(getlink(((pticrrc)(cr->data))->link))==2)
        {
          cr=cr->next;
          continue;
        }
        if (config.autokill)
        {
          makekilllist(((pticrrc)(cr->data))->link);

          addr2str(((pticrrc)(cr->data))->link,tst1);
          write2log(workchar,1,73,tst1);

          if (config.outboundstyle==ama)
            killamafiles(((pticrrc)(cr->data))->link);
          else
            killbinkfiles(((pticrrc)(cr->data))->link);

          clearcollect(killnams,free);
          mychdir(config.outtics);
        }
      }

      cr=cr->next;
    }

    clearcollect(ticsrec,freeticrrc);

  } else
  {
    // Тип OutBound'а - FileBoxes
    mychdir(config.outbound);
    #ifndef _MSC_VER
    rc=_dos_findfirst("*.*",_A_SUBDIR+_A_NORMAL,&dirinfo);
    #else
    rc=_findfirst("*.*",&dirinfo);
    #endif
    while (!rc)
    {
      if ((dirinfo.name[0]=='.') || ((dirinfo.attrib & _A_SUBDIR)!=_A_SUBDIR))
      {
        #ifdef _MSC_VER
        rc=_findnext(rc,&dirinfo);
        #else
        rc=_dos_findnext(&dirinfo);
        #endif
        continue;
      }

      strcpy(tst1,config.outbound);
      strcat(tst1,dirinfo.name);
      strcat(tst1,"/");

      checkfilebox(tst1);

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
  }
}

#endif