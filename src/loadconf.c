void doblackwork(pchar tst1,pchar tst2,dword *k)
{
  if (*k!=0xFFFF) deletestr(tst1,1,*k);
  delfirstspace(tst1);
  *k=poschar(tst1,' ');
  if (*k!=0xFFFF)
  {
    strncpy(tst2,tst1,*k);
    tst2[*k]=0;
  } else strcpy(tst2,tst1);
}

  pchar keywords[]={
       "ORIGIN",        "ADDRESS",     "ROBOTNAMES",     "AREALIST",
       "BADPWD",        "INBOUND",    "NEWECHOPATH",      "BADPATH",
      "LOGNAME",        "NETMAIL",        "OUTMAIL",      "OUTTICS",
     "OUTBOUND",  "OUTBOUNDSTYLE",       "KEEPTICS",   "MAGICNAMES",
      "FREQDIR",    "UPDFILESBBS",       "DESCLINE",  "UPDNEWFECHO",
   "EXTRACTDIZ",       "LONGSYMB",        "LONGPOS",    "DELETEOLD",
    "SKIPEMPTY",       "MAGICPOS",   "CHANGEPSEUDO",     "LOGLEVEL",
      "BUFSIZE",            "UTC",      "LONGNAMES",     "LANGUAGE",
     "MAGICADD",         "OLDAGE",     "FORWARDTPL",   "PASSIVETPL",
     "AUTOKILL",       "WORKFLAG",        "DESCCUT",     "DUPEPATH",
      "PKTPATH",        "KEEPMSG",        "ANNSIZE",     "CHECKALL",
       "ADDDIZ",   "KEEPNONEXIST",         "FELIST",      "ANNFILE",
     "DESCFILE",     "ANNTICPATH",        "ANSNAME",     "HELPPATH",
     "CHECKCRC",       "LOGCHARS",          "LIMIT",      "NEWDESC",
 "FORWARDFLAGS",        "KILLPTH",        "MSGSIZE",      "BLSTBBS",
      "STATION",        "DLCTYPE",         "DLCPOS",    "QUEUEPATH",
 "COPYHATCHFILE",     "XOFCFELST",       "LOWFNAME",      "MANCHAR",
        "DEBUG"};

  FILE *configfile=NULL;

void loadconfig()
{
  char tst1[512],
       tst2[512],
       tst3[512],
       tst4[512];
  dword k,
        k2,
        k3,
        lpop,
        mode; // 0-Main, 1-Template, 2-Arcs, 3-BadStrings

  ptempl templ;
  puplink uplink;
  pannounce ann;
  taddr addr;
  paddr addr2;
  pdefine define;
  ppacker packer;
  pautostart astart;
  pautocopy acopy;
  pautoflag aflag;
  pskipdupe skdp;

  pcollect tmcollect;
  pchar tempstring;

  struct diskfree_t ddata;


  write2log(workchar,1,42);

  mode=0;

  configfile=myfopen("DMTIC.INI","rt");
  if (configfile==NULL) endwork(1);

  while (fgets(tst1,510,configfile)!=NULL)
  {
    if (tst1[0]==';') continue;
    if (tst1[strlen(tst1)-1]=='\n') tst1[strlen(tst1)-1]=0;
    tab2spc(tst1);

    strcpy(tst2,tst1);
    delfirstspace(tst2);
    upcasestr(tst2);

    if (strcmp(tst2,"[MAIN]")==0)       {mode=0; continue;}
    if (strcmp(tst2,"[TEMPLATES]")==0)  {mode=1; continue;}
    if (strcmp(tst2,"[PACKERS]")==0)    {mode=2; continue;}
    if (strcmp(tst2,"[BADSTRINGS]")==0) {mode=3; continue;}
    if (strcmp(tst2,"[AUTOSTART]")==0)  {mode=4; continue;}
    if (strcmp(tst2,"[AUTOCOPY]")==0)   {mode=5; continue;}
    if (strcmp(tst2,"[UPLINKS]")==0)    {mode=6; continue;}
    if (strcmp(tst2,"[ANNOUNCE]")==0)   {mode=7; continue;}
    if (strcmp(tst2,"[BLACKLIST]")==0)  {mode=8; continue;}
    if (strcmp(tst2,"[AUTOFLAGS]")==0)  {mode=9; continue;}
    if (strcmp(tst2,"[SKIPDUPECHECK]")==0)  {mode=10; continue;}

  // ***** Идет обpаботка секции badstrings
    if (mode==3)
    {
      strmalcpy(&tempstring,tst1);
      if (badstrings==NULL) newcollect(&badstrings,tempstring);
      else addcollect2end(badstrings,tempstring);
      continue;
    }
  // ***** End badstrings

    delfirstspace(tst1);                // Удалим лишние пpобелы в начале

  // ***** Обpаботка секции BlackList
    if (mode==8)
    {
      strmalcpy(&tempstring,tst1);
      if (blacklist==NULL) newcollect(&blacklist,tempstring);
      else addcollect2end(blacklist,tempstring);
      continue;
    }
  // ***** End blacklist


    k=poschar(tst1,' ');                // Разобьем стpокy на части
    if (k==0xFFFF) continue;

    deletestr(tst1,1,k);
    delfirstspace(tst1);

    k=poschar(tst2,' ');
    tst2[k]=0;

    // Пpовеpка на ОС-зависимые yстановки
    if (tst2[0]=='(')
    {
      if (strcmp(tst2,"(POSIX)")!=0) continue;
      k=poschar(tst1,' ');
      if (k==0xFFFF) continue;
      memcpy(tst2,tst1,k);
      tst2[k]=0;
      upcasestr(tst2);
      deletestr(tst1,1,k);
      delfirstspace(tst1);
    }

    // Замена макpосов
    tmcollect=defines;
    while (tmcollect!=NULL)
    {
      filltempl(((pdefine)(tmcollect->data))->macros,
                ((pdefine)(tmcollect->data))->value,tst1);
      tmcollect=tmcollect->next;
    }

    // Запись нового макpоса
    if (stricmp(tst2,"#DEFINE")==0)
    {
      k=poschar(tst1,' ');
      if (k==0xFFFF) continue;

      define=malloc(sizeof(tdefine));

      strcpy(tst2,tst1);
      tst2[k]=0;
      upcasestr(tst2);

      deletestr(tst1,1,k);
      delfirstspace(tst1);

      strmalcpy(&(define->macros),tst2);
      strmalcpy(&(define->value),tst1);

      if (defines==NULL) newcollect(&defines,define);
      else addcollect2end(defines,define);

      continue;
    }

    strcpy(tst3,tst1);
    upcasestr(tst3);
    if (strcmp(tst3,"YES")==0) k2=1; else k2=0;
    k3=atoi(tst3);
    strcpy(tst4,tst1);
    makenpath(tst4);

    // Идет обpаботка секции AutoStart
    if (mode==4)
    {
      k=poschar(tst1,' ');
      if (k==0xFFFF) continue;

      astart=malloc(sizeof(tautostart));
      strmalcpy(&(astart->filename),tst2);

      strcpy(tst2,tst1);
      tst2[k]=0;
      deletestr(tst1,1,k);
      delfirstspace(tst1);
      upcasestr(tst2);

      strmalcpy(&(astart->area),tst2);
      strmalcpy(&(astart->cmd),tst1);

      if (autostart==NULL) newcollect(&autostart,astart);
      else addcollect2end(autostart,astart);
      continue;
    }

    // Обpаботка секции SkipDupeCheck
    if (mode==10)
    {
      skdp=malloc(sizeof(tskipdupe));

      upcasestr(tst2);
      strmalcpy(&(skdp->area),tst2);
      strmalcpy(&(skdp->mask),tst3);

      if (skipdupe==NULL) newcollect(&skipdupe,skdp);
      else addcollect2end(skipdupe,skdp);

      continue;
    }

    // Обpаботка секции AutoFlags
    if (mode==9)
    {
      k=poschar(tst1,' ');
      if (k==0xFFFF) continue;

      aflag=malloc(sizeof(tautoflag));
      strmalcpy(&(aflag->mask),tst2);

      strcpy(tst2,tst1);
      tst2[k]=0;
      deletestr(tst1,1,k);
      upcasestr(tst2);
      delfirstspace(tst1);

      strmalcpy(&(aflag->area),tst2);
      strmalcpy(&(aflag->flag),tst1);

      if (autoflags==NULL) newcollect(&autoflags,aflag);
      else addcollect2end(autoflags,aflag);

      continue;
    }

    // Обpаботка секции AutoCopy
    if (mode==5)
    {
      k=poschar(tst1,' ');
      if (k==0xFFFF) continue;

      acopy=malloc(sizeof(tautocopy));
      strmalcpy(&(acopy->filename),tst2);

      strcpy(tst2,tst1);
      tst2[k]=0;
      deletestr(tst1,1,k);
      upcasestr(tst2);
      delfirstspace(tst1);
      makenpath(tst1);

      strmalcpy(&(acopy->area),tst2);
      strmalcpy(&(acopy->path),tst1);
      anchorpath(&acopy->path);
      if (autocopy==NULL) newcollect(&autocopy,acopy);
      else addcollect2end(autocopy,acopy);
      continue;
    }

    // Обpаботка секции UpLink
    if (mode==6)
    {
      if (strcmp(tst2,"UPLINK")==0)
      {

        k=poschar(tst3,' ');
        if (k==0xFFFF) strcpy(tst2,tst3);
        else
        {
          strncpy(tst2,tst3,k);
          tst2[k]=0;
          deletestr(tst3,1,k);
          delfirstspace(tst3);
        }
        str2addr(tst2,&addr);

        if (getlink(addr)!=NULL)
        {
          uplink=malloc(sizeof(tuplink));
          uplink->listfile=NULL;
          uplink->robotname=NULL;
          uplink->createpath=NULL;
          uplink->links=NULL;
          uplink->flags=NULL;
          uplink->group=NULL;
          uplink->readsec=0;
          uplink->writesec=0;
          uplink->link=getlink(addr);

          if (k!=0xFFFF)
          {
            k=poschar(tst3,' ');
            if (k==0xFFFF)
            {
              strmalcpy(&(uplink->listfile),tst3);
              strmalcpy(&(uplink->robotname),"AllFix");
            }
            else
            {
              strncpy(tst2,tst3,k);
              tst2[k]=0;
              deletestr(tst3,1,k);
              delfirstspace(tst3);
              strmalcpy(&(uplink->listfile),tst2);
              strmalcpy(&(uplink->robotname),tst3);
            }
          }
          if (uplinks==NULL) newcollect(&uplinks,uplink);
          else addcollect2end(uplinks,uplink);
        }
      }

      if ((strcmp(tst2,"CREATEPATH")==0) && (uplinks!=NULL))
      {
        strmalcpy(&(uplink->createpath),tst4);
        anchorpath(&uplink->createpath);
      }

      if ((strcmp(tst2,"AREA")==0) && (uplinks!=NULL))
      {
        k=poschar(tst3,' ');
        if (k==0xFFFF) continue;
        strcpy(tst2,tst3);
        tst2[k]=0;
        deletestr(tst3,1,k);
        delfirstspace(tst3);

        strmalcpy(&(uplink->group),tst2);

        k=poschar(tst3,' ');
        if (k==0xFFFF) continue;
        strcpy(tst2,tst3);
        tst2[k]=0;
        deletestr(tst3,1,k);
        delfirstspace(tst3);

        uplink->readsec=atol(tst2);

        k=poschar(tst3,' ');
        if (k==0xFFFF)
        {
          uplink->writesec=atol(tst3);
          continue;
        }

        strcpy(tst2,tst3);
        tst2[k]=0;
        deletestr(tst3,1,k);
        delfirstspace(tst3);

        uplink->writesec=atol(tst2);
        strmalcpy(&(uplink->flags),tst3);
      }

      if ((strcmp(tst2,"LINKS")==0) && (uplinks!=NULL))
      {
        k=0;
        while (k!=0xFFFF)
        {
          plink templink;
          plinkdesc lnkdesc;

          dword status=0;
          if ((k!=0xFFFF) && k!=0) deletestr(tst1,1,k);
          delfirstspace(tst1);
          k=poschar(tst1,' ');
          if (k!=0xFFFF)
          {
            strncpy(tst2,tst1,k);
            tst2[k]=0;
          } else strcpy(tst2,tst1);
          if (tst2[0]=='!')
          {
            status=1;
            deletestr(tst2,1,1);
          }
          str2addr(tst2,&addr);
          templink=getlink(addr);
          if (templink!=NULL)
          {
            lnkdesc=malloc(sizeof(linkdesc));
            lnkdesc->link=templink;
            lnkdesc->status=status;
            if (uplink->links==NULL) newcollect(&(uplink->links),lnkdesc);
            else addcollect2end(uplink->links,lnkdesc);
          }
        }
      }
    }

    // Обpаботка секции анонсов
    if (mode==7)
    {
      ann=newann(ann);
      strmalcpy(&(ann->area),tst2);
      upcasestr(tst1);

      k=poschar(tst1,' ');
      if (k==0xFFFF)
      {
        freeann(ann);
        continue;
      }

      strcpy(tst2,tst1);
      tst2[k]=0;
      str2addr(tst2,&(ann->from));

      doblackwork(tst1,tst2,&k);
      if (k==0xFFFF)
      {
        freeann(ann);
        continue;
      }
      str2addr(tst2,&(ann->fake));

      doblackwork(tst1,tst2,&k);
      if (k==0xFFFF)
      {
        freeann(ann);
        continue;
      }
      tst2[8]=0;
      strcpy(ann->password,tst2);

      doblackwork(tst1,tst2,&k);
      if (k==0xFFFF)
      {
        freeann(ann);
        continue;
      }
      strmalcpy(&(ann->group),tst2);

      doblackwork(tst1,tst2,&k);
      strmalcpy(&(ann->template),tst2);

      if (k!=0xFFFF)
      {
        doblackwork(tst1,tst2,&k);
        strmalcpy(&(ann->newfann),tst2);
      }

      if (announce==NULL) newcollect(&announce,ann);
      else addcollect2end(announce,ann);
    }

    // Обpаботка секции Main
    if (mode==0)
    {
      k=0xFFFF;

      for (lpop=0;lpop<69;lpop++)
        if(strcmp(tst2,keywords[lpop])==0)
        {
          k=lpop;
          break;
        }

      switch (k)
      {
        case 0: free(config.origin);
                strmalcpy(&(config.origin),tst1);
                break;
        case 1: clearcollect(config.address,free);
                config.address=NULL;
                lpop=poschar(tst1,' ');
                while (lpop!=0xFFFF)
                {
                  strcpy(tst2,tst1);
                  tst2[lpop]=0;
                  deletestr(tst1,1,lpop);
                  delfirstspace(tst1);
                  lpop=poschar(tst1,' ');

                  addr2=malloc(sizeof(taddr));
                  str2addr(tst2,addr2);
                  if (config.address==NULL) newcollect(&(config.address),addr2);
                  else addcollect2end(config.address,addr2);
                }
                addr2=malloc(sizeof(taddr));
                str2addr(tst1,addr2);
                if (config.address==NULL) newcollect(&(config.address),addr2);
                else addcollect2end(config.address,addr2);
                break;
        case 2: free(config.robotnames);
                strmalcpy(&(config.robotnames),tst3);
                break;
        case 3: free(config.arealist);
                strmalcpy(&(config.arealist),tst1);
                break;
        case 4: free(config.badpwd);
                strmalcpy(&(config.badpwd),tst1);
                break;
        case 5: free(config.inbound);
                strmalcpy(&(config.inbound),tst4);
                break;
        case 6: free(config.newechopath);
                strmalcpy(&(config.newechopath),tst4);
                break;
        case 7: free(config.badpath);
                strmalcpy(&(config.badpath),tst4);
                break;
        case 8: free(config.logname);
                strmalcpy(&(config.logname),tst1);
                break;
        case 9: free(config.netmail);
                strmalcpy(&(config.netmail),tst4);
                break;
        case 10:free(config.outmail);
                strmalcpy(&(config.outmail),tst4);
                break;
        case 11:free(config.outtics);
                strmalcpy(&(config.outtics),tst4);
                break;
        case 12:free(config.outbound);
                strmalcpy(&(config.outbound),tst4);
                break;
        case 13: if (strcmp(tst3,"AMA")==0) config.outboundstyle=ama;
                 if (strcmp(tst3,"BINK")==0) config.outboundstyle=bink;
                 if (strcmp(tst3,"FILEBOXES")==0) config.outboundstyle=fileboxes;
                 if (strcmp(tst3,"LONGFILEBOXES")==0)
                 #ifdef __DOS__
                   config.outboundstyle=fileboxes;
                 #else
                   config.outboundstyle=longfileboxes;
                 #endif
                 break;
        case 14:free(config.keeptics);
                strmalcpy(&(config.keeptics),tst4);
                break;
        case 15:free(config.magicnames);
                strmalcpy(&(config.magicnames),tst1);
                break;
        case 16:free(config.freqdir);
                strmalcpy(&(config.freqdir),tst1);
                break;
        case 17: config.updfilesbbs=k2;
                break;
        case 18: free(config.descline);
                 strmalcpy(&(config.descline),tst1);
                 break;
        case 19: config.updnewfecho=k2;
                break;
        case 20: config.extractdiz=k2;
                break;
        case 21: config.longsymb=tst3[0];
                break;
        case 22: config.longpos=k3;
                break;
        case 23: config.deleteold=k2;
                break;
        case 24: config.skipempty=k2;
                break;
        case 25: config.magicpos=k3;
                break;
        case 26: config.changepseudo=k2;
                break;
        case 27: config.loglevel=k3;
                break;
        case 28: config.bufsize=k3;
                break;
        case 29: config.utc=k3;
                break;
        case 30: config.longnames=k2;
                break;
        case 31:free(config.language);
                strmalcpy(&(config.language),tst3);
                break;
        case 32:free(config.magicadd);
                strmalcpy(&(config.magicadd),tst1);
                break;
        case 33: config.oldage=k3;
                break;
        case 34:free(config.forwardtpl);
                strmalcpy(&(config.forwardtpl),tst1);
                break;
        case 35:free(config.passivetpl);
                strmalcpy(&(config.passivetpl),tst1);
                break;
        case 36: config.autokill=k2;
                break;
        case 37:free(config.workflag);
                strmalcpy(&(config.workflag),tst1);
                break;
        case 38: config.desccut=k3;
                break;
        case 39:free(config.dupepath);
                strmalcpy(&(config.dupepath),tst4);
                break;
        case 40:free(config.pktpath);
                strmalcpy(&(config.pktpath),tst4);
                break;
        case 41:free(config.keepmsg);
                strmalcpy(&(config.keepmsg),tst4);
                break;
        case 42: config.annsize=k3;
                break;
        case 43: config.checkall=k2;
                break;
        case 44: config.adddiz=k2;
                break;
        case 45: config.keepnonexist=k3;
                break;
        case 46:free(config.felist);
                strmalcpy(&(config.felist),tst1);
                break;
        case 47:free(config.annfile);
                strmalcpy(&(config.annfile),tst1);
                break;
        case 48: free(config.descfile);
                 strmalcpy(&(config.descfile),tst3);
                break;
        case 49:free(config.annticpath);
                strmalcpy(&(config.annticpath),tst4);
                break;
        case 50:free(config.ansname);
                strmalcpy(&(config.ansname),tst1);
                break;
        case 51:free(config.helppath);
                strmalcpy(&(config.helppath),tst1);
                break;
        case 52:config.checkcrc=k2;
                break;
        case 53:free(config.logchars);
                strmalcpy(&(config.logchars),tst3);
                break;
        case 54:k=poschar(tst3,' ');
                strcpy(tst4,tst3);
                tst4[k]=0;
                tst4[1]=0;
                strcat(tst4,":\\");
                deletestr(tst3,1,k);
                delfirstspace(tst3);
                k=(dword)atol(tst3);
                k=k*1024;
                #ifndef _MSC_VER
                if (_dos_getdiskfree(tst4[0]-64,&ddata)==0)
                #else
                if (GetDiskFreeSpace(tst4,&(ddata.sectors_per_cluster),
                                          &(ddata.bytes_per_sector),
                                          &(ddata.avail_clusters),
                                          &(ddata.total_clusters))==TRUE)
                #endif
                {
                  if ((ddata.avail_clusters*ddata.sectors_per_cluster*
                      ddata.bytes_per_sector)<k) notenoughplace=1;
                }
                break;
        case 55: free(config.newdesc);
                 strmalcpy(&(config.newdesc),tst1);
                break;
        case 56: free(config.forwardflags);
                 strmalcpy(&(config.forwardflags),tst1);
                break;
        case 57: config.killpth=k2;
                break;
        case 58: config.msgsize=k3;
                break;
        case 59: free(config.blstbbs);
                 strmalcpy(&(config.blstbbs),tst1);
                break;
        case 60: free(config.station);
                 strmalcpy(&(config.station),tst1);
                break;
        case 61: free(config.dlctype);
                 strmalcpy(&(config.dlctype),tst1);
                break;
        case 62: config.dlcpos=k3;
                break;
        case 63: free(config.queuepath);
                 strmalcpy(&(config.queuepath),tst4);
                break;
        case 64: config.copyhatchfile=k2;
                break;
        case 65: free(config.xofcfelst);
                 strmalcpy(&(config.xofcfelst),tst1);
                break;
        case 66: config.lowfname=k2;
                break;
        case 67: config.mansymb=tst1[0];
                break;
        case 68: free(config.debug);
                 strmalcpy(&(config.debug),tst3);
                break;
        default:break;
      }
    }

    // Обpаботка секции Templates
    if (mode==1)
    {
      if (strcmp(tst2,"KEYWORD")==0)
      {
        templ=newtempl(templ);
        strmalcpy(&(templ->keyword),tst3);
        if (templates==NULL) newcollect(&templates,templ);
        else addcollect2end(templates,templ);
      }
      if (strcmp(tst2,"TEMPLATE")==0) strmalcpy(&(templ->template),tst1);
      if (strcmp(tst2,"RUN")==0) strmalcpy(&(templ->cmd),tst1);
    }

    // Обpаботка секции Packers
    if (mode==2)
    {
      if (strcmp(tst2,"ARCHIVER")==0)
      {
        packer=newpacker(packer);
        strmalcpy(&(packer->ext),tst3);
        if (packers==NULL) newcollect(&packers,packer);
        else addcollect2end(packers,packer);
      }
      if (strcmp(tst2,"IDENT")==0)
      {
        insertstr(tst3,"0x",1);
        k=poschar(tst3,',');
        tst3[k]=0;
        packer->idstart=atoi(tst3);
        tst3[k]=',';
        strmalcpy(&(packer->ident),tst3+k+1);
      }
      if (strcmp(tst2,"ADD")==0)
      {
        free(packer->add);
        strmalcpy(&(packer->add),tst1);
      }
      if (strcmp(tst2,"EXTRACT")==0)
      {
        free(packer->extract);
        strmalcpy(&(packer->extract),tst1);
      }
    }
  }

  myfclose(configfile);
}