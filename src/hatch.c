#ifndef HATCH_INCLUDED
#define HATCH_INCLUDED

void hatchfile(unsigned int hnarg, char *hargv[])
{
  char tst1[512],
       tst2[512],
       tst3[512];

  pticrec ttic;

  dword lk,
        dmode,
        lpop,
        lm,
        comm,
        kill;

  FILE *fp,
       *f1;

  pchar tempstring;

  parea area;

  pcollect cr;

  if (hnarg<4)
  {
    write2log(errchar,1,51);
    return;
  }

  area=getarea(hargv[3]);
  if (area==NULL)
  {
    write2log(errchar,1,52,hargv[3]);
    return;
  }

  if (((area->flags==NULL) || (poschar(area->flags,'P')==0xFFFF)) ||
       (config.queuepath==NULL)) createdirs(area->path);

  mychdir(area->path);
  if (!checkfile(hargv[2]))
  {
    write2log(errchar,1,53,hargv[2]);
    return;
  }

  write2log(workchar,1,54,hargv[2],hargv[3]);

  ttic=malloc(sizeof(struct ticrec));
  inittic(ttic);

  #ifdef __NT__
  debug2log('F',"Converting filename to 866 charset");
  win2dos(hargv[2]);
  #endif

  debug2log('F',"Getting path from filename");
  getonlydir(hargv[2],tst1);

  lk=strlen(tst1);
  if ((lk) && (stricmp(tst1,area->path)!=0))
  {
    strmalcpy(&(ttic->hatchname),hargv[2]);

    if ((config.copyhatchfile) &&
       ( ((area->flags==NULL) || (poschar(area->flags,'P')==0xFFFF)) ||
       (config.queuepath==NULL)))
    {
      debug2log('F',"Let's copy this damn file to %s",area->path);
      mychdir(tst1);
      copyfile(hargv[2]+lk,area->path);
      mychdir(area->path);
      free(ttic->hatchname);
      ttic->hatchname=NULL;
    }
  }

  if ( ((area->flags!=NULL) && (poschar(area->flags,'P')!=0xFFFF)) &&
       (config.queuepath!=NULL))
  {
    if (ttic->hatchname!=NULL)
    {
      getonlydir(ttic->hatchname,tst1);
      lk=strlen(tst1);
      makenpath(tst1);
      mychdir(tst1);
      copyfile(ttic->hatchname+lk,config.queuepath);
    }
    else
    {
      mychdir(area->path);
      copyfile(ttic->filename,config.queuepath);
      remove(ttic->filename);
    }
  }

  dmode=0;
  lm=0;
  tst2[0]=0;

  debug2log('F',"Analyzing command line parametres");
  for (lpop=4;lpop<hnarg;lpop++)
  {

    strcpy(tst1,hargv[lpop]);
    if (tst1[0]=='-')
    {
      upcasestr(tst1);
      switch (tst1[1])
      {
        case 'D': dmode=1;
                  strcpy(tst2,hargv[lpop]+2);
                  break;
        case 'R': dmode=0;
                  strmalcpy(&(ttic->replace),hargv[lpop]+2);
                  break;
        case 'A': dmode=0;
                  strmalcpy(&(ttic->magic),hargv[lpop]+2);
                  break;
        case 'G': lm=lpop;
                  dmode=0;
                  break;
        default : if (dmode) {strcat(tst2," ");strcat(tst2,hargv[lpop]);}
                  break;
      }
    }
    else
    if (dmode)
    {
      strcat(tst2," ");
      strcat(tst2,tst1);
    }
  }

  debug2log('F',"Changing @ADDR to its value");
  if (tst2[0])
  {
    debug2log('F',"Description: %s",tst2);
    addr2str(area->useaka,tst3);
    filltempl2("@ADDR",tst3,tst2);
    #ifdef __NT__
    debug2log('F',"Converting description to 866 charset");
    win2dos(tst2);
    #endif
    strmalcpy(&tempstring,tst2);
    newcollect(&(ttic->desc),tempstring);
    debug2log('F',"Result description: %s",tst2);
  }

  strmalcpy(&(ttic->area),area->area);
  ttic->origin=area->useaka;
  strmalcpy(&(ttic->filename),hargv[2]+lk);
  ttic->bad=good;

  debug2log('F',"Retrieving CRC and file size");

  if (ttic->hatchname!=NULL)
  {
    ttic->crc=getcrc(ttic->hatchname);
    f1=fopen(ttic->hatchname,"rb");
  }
  else
  {
    ttic->crc=getcrc(ttic->filename);
    f1=fopen(ttic->filename,"rb");
  }

  ttic->filesize=filelength(fileno(f1));
  myfclose(f1);

  if ((lm) && (strlen(hargv[lm])>2))
  {
    fp=myfopen(hargv[lm]+2,"rt");
    if (fp!=NULL)
    {
      while (fgets(tst1,256,fp)!=NULL)
      {
        addr2str(area->useaka,tst3);
        filltempl2("@ADDR",tst3,tst1);
        if (tst1[strlen(tst1)-1]=='\n') tst1[strlen(tst1)-1]=0;

        strmalcpy(&tempstring,tst1);
        if (ttic->desc==NULL) newcollect(&ttic->desc,tempstring);
        else addcollect2end(ttic->desc,tempstring);
      }
      myfclose(fp);
    }
  } 

  addr2str(area->useaka,tst3);
  strmalcpy(&tempstring,tst3);
  newcollect(&(ttic->seenby),tempstring);

  if ((ttic->desc==NULL) && (config.extractdiz))
  {
    debug2log('F',"There is no description found. Let's try FILE_ID.DIZ");
    if (lk)
    {
      getonlydir(hargv[2],tst1);
      mychdir(tst1);
    }
    else mychdir(area->path);

    extractdiz(ttic);
    ttic->desc=ttic->newdesc;
    ttic->newdesc=NULL;

    #ifndef _MSC_VER
    _dos_setfileattr("FILE_ID.DIZ",_A_NORMAL);
    #else
    SetFileAttributes("FILE_ID.DIZ",_A_NORMAL);
    #endif
    remove("FILE_ID.DIZ");

    mychdir(area->path);
  }

  if ((ttic->desc==NULL) && (!lm))
  {
    if (lk)
    {
      getonlydir(hargv[2],tst1);
      mychdir(tst1);
    }
    else mychdir(area->path);

    debug2log('F',"And at last! Let's try to get description from %s",config.descfile);

    fp=myfopen(config.descfile,"rt");
    if (fp!=NULL)
    {
      while (fgets(tst1,256,fp)!=NULL)
      {
        tab2spc(tst1);
        if (tst1[strlen(tst1)-1]=='\n') tst1[strlen(tst1)-1]=0;

        debug2log('F',"Analyzing: %s",tst1);

        strcpy(tst2,tst1);
        delfirstspace(tst2);
        comm=0;

        if (config.longpos)
        {
          comm=1;
          for (lpop=0;lpop<config.longpos;lpop++) if (tst1[lpop]!=32) comm=0;
        }

        if ((config.longsymb) && (tst2[0]==config.longsymb)) comm=1;

        if ((config.dlctype!=NULL) && (tst1[config.dlcpos]==config.dlctype[0])) comm=0;

        if (comm) debug2log('F',"Just another comment line");
        else debug2log('F',"First description line");

        if (comm && kill)
        {
          if ((config.longsymb) && (tst2[0]==config.longsymb)) deletestr(tst2,1,1);
          strmalcpy(&tempstring,tst2);
          if (ttic->desc==NULL) newcollect(&(ttic->desc),tempstring);
          addcollect2end(ttic->desc,tempstring);
          continue;
        }

        if (!comm)
        {
          lpop=poschar(tst1,' ');
          if (lpop==0xFFFF) continue;

          strncpy(tst2,tst1,lpop);
          tst2[lpop]=0;
          kill=0;
          if (stricmp(tst2,ttic->filename)==0)
          {
            kill=1;
            if (config.dlctype!=NULL)
              strmalcpy(&tempstring,tst2+config.dlcpos+strlen(config.dlctype));
            else
              strmalcpy(&tempstring,tst2+config.dlcpos);

            if (ttic->desc==NULL) newcollect(&(ttic->desc),tempstring);
            else addcollect2end(ttic->desc,tempstring);
          }
        }
      } /*while*/
      myfclose(fp);
    }
  }

  ttic->from=area->useaka;

  if (area->tics==NULL) newcollect(&(area->tics),ttic);
  else addcollect2end(area->tics,ttic);

  if ((config.updfilesbbs) && (ttic->hatchname==NULL))
  {
    debug2log('F',"Updating description files");
    if (config.deleteold)
    {
      strmalcpy(&tempstring,ttic->filename);
      newcollect(&cr,tempstring);
      deletedescs(area->path,cr);
      clearcollect(cr,free);
    }
    writedescs();
  }
}
#endif