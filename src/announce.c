#ifndef ANNOUNCE_INCLUDED
#define ANNOUNCE_INCLUDED

// Анонсиpовать новyю файлэхy area, пpишедшyю от from
void announceecho(pchar area,taddr from,pchar areadesc,pannounce ann)
{
  FILE *f1,
       *f2;
  char tst1[256],
       tst3[256],
       tempstr[128];
  msgrec mr;

  if (config.pktpath==NULL) return;

  if ((checkgroup(getarea(area)->group,ann->group)==0) &&
      (strcmp(ann->group,"*")!=0)) return;

  mychdir(selfpath);

  f1=fopen(ann->newfann,"rt");
  if (f1==NULL)
  {
    write2log(errchar,3,0,ann->newfann,strerror(errno));
    return;
  }

  f2=fopen("DMTANN.$$$","wt");
  if (f1==NULL)
  {
    write2log(errchar,3,0,"DMTANN.$$$",strerror(errno));
    myfclose(f1);
    return;
  }

  addr2str(from,tempstr);

  write2log(workchar,1,76,area,ann->area);

  while(fgets(tst1,250,f1)!=NULL)
  {
    filltempl2("@STATION",config.station,tst1);
    filltempl2("@A",area,tst1);
    filltempl2("@D",areadesc,tst1);
    filltempl2("@F",tempstr,tst1);
    fputs(tst1,f2);
  }
  myfclose(f1);
  myfclose(f2);

  tst3[0]=0;

  strcpy(tst1,"--- DM Tic ");
  strcat(tst1,vernum);
  strcat(tst1,"-");
  strcat(tst1,osver);

  mr.origaddress=ann->from;
  mr.destaddress=ann->from;
  strmalcpy(&(mr.from),config.ansname);
  strmalcpy(&(mr.to_),"All");
  strmalcpy(&(mr.subj),"New fileecho report");
  mr.flagstring=NULL;
  strmalcpy(&(mr.tearline),tst1);
  strmalcpy(&(mr.origin),config.origin);
  strmalcpy(&(mr.pid),tst1+4);
  mr.attribute=_LOC;

  whl(msgidgen(),tst1,16);
  padleft(tst1,'0',8);
  strcat(tst1,".pkt");
  insertstr(tst1,config.pktpath,1);

  createpacket(mr,"DMTANN.$$$",tst1,ann->area,ann->password,ann->fake);

  remove("DMTANN.$$$");

  free(mr.tearline);
  free(mr.origin);
  free(mr.from);
  free(mr.to_);
  free(mr.pid);
  free(mr.subj);
}

FILE *testannounce(dword *strcut,dword *annpart,FILE *f,pchar pktname,msgrec *mr,pannounce ann)
{
  char tst1[512];
  if ((*strcut)==config.annsize)
  {
    fputs("\n *** Continued on next page ***\n",f);
    myfclose(f);
    if ((*annpart)==1)
      createpacket(*mr,"DMTANN.$$$",pktname,ann->area,ann->password,ann->fake);
    else
      add2pkt(*mr,"DMTANN.$$$",pktname,ann->area);
    remove("DMTANN.$$$");

    f=myfopen("DMTANN.$$$","wt");
    if (f==NULL) return(f);
    fputc(13,f);
    fputs(" *** Continued from previous page ***\n",f);
    whl(++(*annpart),tst1,10);
    strcat(tst1,"\n");
    insertstr(tst1," *** Part ",1);
    fputs(tst1,f);
    (*strcut)=0;
  }
  return(f);
}

void finishannounce(msgrec *mr,pcollect annst,pcollect annen,
                    pcollect arst,pcollect aren, pcollect fil)
{
  free(mr->tearline);
  free(mr->origin);
  free(mr->from);
  free(mr->to_);
  free(mr->pid);
  free(mr->subj); 

  clearcollect(annst,free);
  clearcollect(aren,free);
  clearcollect(arst,free);
  clearcollect(annen,free);
  clearcollect(fil,free);
}

void announcefiles(pannounce ann)
// анонсиpyет пpишедшие файлы в PKT
{
  FILE *f;
  char tst1[512],
       tst2[512],
       tst3[512],
       pktname[256];

  pchar tempstr;

  pcollect annstart,
           annend,
           arstart,
           arend,
           filepart,
           cr,
           tempareas,
           tempdesc,
           temptics;

  dword annpart=1;
  dword fnum=0;
  dword fsize=0;
  dword allnum=0;
  dword allsize=0;
  dword strcut=0;

  pticrec ttic;

  dword kl,
        lk;
  msgrec mr;

  if ((config.pktpath==NULL) || (announce==NULL)) return;

  // А есть ли вообще файлы для анонса?
  kl=1;
  tempareas=areas;
  while(tempareas!=NULL)
  {

    temptics=((parea)(tempareas->data))->tics;
    kl=1;
    if ((checkgroup(((parea)(tempareas->data))->group,ann->group)==0) &&
        (strcmp(ann->group,"*")!=0))
    {
      tempareas=tempareas->next;
      continue;
    }

    while (temptics!=NULL)
    {
      if (((pticrec)(temptics->data))->bad==good)
      {
        kl=0;
        break;
      }
      temptics=temptics->next;
    }
    if (kl==0) break;
    tempareas=tempareas->next;
  }

  if (kl) return;

  // Пpидyмаем имя PKTшникy

  whl(msgidgen(),pktname,16);
  padleft(pktname,'0',8);
  strcat(pktname,".pkt");
  insertstr(pktname,config.pktpath,1);

  tst3[0]=0;

  // Создадим заголовок для писем

  strcpy(tst1,"--- DM Tic ");
  strcat(tst1,vernum);
  strcat(tst1,"-");
  strcat(tst1,osver);

  strcpy(tst2,config.origin);

  write2log(workchar,1,41,ann->area);

  mychdir(selfpath);

  f=fopen(ann->template,"rt");
  if (f==NULL)
  {
    write2log(errchar,3,0,ann->template,strerror(errno));
    return;
  }

  mr.origaddress=ann->from;
  mr.destaddress=ann->from;
  strmalcpy(&(mr.from),config.ansname);
  strmalcpy(&(mr.to_),"All");
  strmalcpy(&(mr.subj),"New file(s) report");

  mr.flagstring=NULL;
  strmalcpy(&(mr.tearline),tst1);
  mr.origin=malloc(120);
  strcpy(mr.origin,tst2);
  strmalcpy(&(mr.pid),tst1+4);
  mr.attribute=_LOC;

  annstart=NULL;
  annend=NULL;
  arstart=NULL;
  arend=NULL;
  filepart=NULL;

  cr=annstart;
  kl=1;

  // Читаем шаблон анонса

  f=fopen(ann->template,"rt");
  if (f==NULL)
  {
    write2log(errchar,3,0,ann->template,strerror(errno));
    return;
  }

  while (fgets(tst1,250,f)!=NULL)
  {
    if (strcmp(tst1,">---<\n")==0)
    {
      cr=arstart;
      kl=2;
      continue;
    }
    if (strcmp(tst1,">***<\n")==0)
    {
      cr=filepart;
      kl=3;
      continue;
    }
    if (strcmp(tst1,"<***>\n")==0)
    {
      cr=arend;
      kl=4;
      continue;
    }
    if (strcmp(tst1,"<--->\n")==0)
    {
      cr=annend;
      kl=5;
      continue;
    }

    strmalcpy(&tempstr,tst1);
    if (cr==NULL)
    {
      newcollect(&cr,tempstr);
      switch (kl)
      {
        case 1: annstart=cr;
                break;
        case 2: arstart=cr;
                break;
        case 3: filepart=cr;
                break;
        case 4: arend=cr;
                break;
        case 5: annend=cr;
                break;
        default: break;
      }
    }
    else addcollect2end(cr,tempstr);
  }
  myfclose(f);

  // Записываем сам анонс

  f=myfopen("DMTANN.$$$","wt");
  if (f==NULL)
  {
    write2log(errchar,3,0,"DMTANN.$$$",strerror(errno));
    return;
  }

  // Запись начальной части
  strcpy(tst3,"DM Tic ");
  strcat(tst3,vernum);
  strcat(tst3,"-");
  strcat(tst3,osver);
  cr=annstart;
  while (cr!=NULL)
  {
    strcpy(tst1,(pchar)(cr->data));
    filltempl2("@VER",tst3,tst1);
    filltempl2("@STATION",config.station,tst1);
    fputs(tst1,f);
    strcut++;
    cr=cr->next;
  }

  // Запись основной инфоpмации
  tempareas=areas;
  while(tempareas!=NULL)
  {

    // пpовеpим, есть ли в области, что анонсиpовать
    temptics=((parea)(tempareas->data))->tics;
    kl=1;

    if ((checkgroup(((parea)(tempareas->data))->group,ann->group)==0) &&
        (strcmp(ann->group,"*")!=0))
    {
      tempareas=tempareas->next;
      continue;
    }

    while (temptics!=NULL)
    {
      if (((pticrec)(temptics->data))->bad==good)
      {
        kl=0;
        break;
      }
      temptics=temptics->next;
    }

    if (kl)
    {
      tempareas=tempareas->next;
      continue;
    }

    temptics=((parea)(tempareas->data))->tics;

    // Запишем заголовок для области
    cr=arstart;
    while (cr!=NULL)
    {
      strcpy(tst1,(pchar)(cr->data));
      filltempl2("@AREA",((parea)(tempareas->data))->area,tst1);
      filltempl2("@DESC",((parea)(tempareas->data))->desc,tst1);
      fputs(tst1,f);
      strcut++;
      f=testannounce(&strcut,&annpart,f,pktname,&mr,ann);
      if (f==NULL)
      {
        finishannounce(&mr,annstart,annend,arstart,arend,filepart);
        return;
      }
      cr=cr->next;
    }

    fnum=0;
    fsize=0;

    while (temptics!=NULL)
    {
      ttic=(pticrec)(temptics->data);

      if (ttic->bad==good)
      {
        fnum++;
        fsize+=ttic->filesize;

        tempdesc=ttic->desc;
        if (ttic->newdesc!=NULL) tempdesc=ttic->newdesc;

        // Запишем файлик в анонс
        cr=filepart;
        while (cr!=NULL)
        {
          strcpy(tst1,(pchar)(cr->data));

          whlsc(ttic->filesize,tst2);
          filltempl2("@S",tst2,tst1);
          addr2str(ttic->origin,tst2);
          filltempl2("@O",tst2,tst1);
          addr2str(ttic->from,tst2);
          filltempl2("@L",tst2,tst1);
          strcpy(tst2,ttic->filename);
          if (config.lowfname) locasestr(tst2);
          filltempl2("@F",tst2,tst1);

          lk=posstr(tst1,"@D");
          if ((lk!=0xFFFF) && (tempdesc==NULL))
          {
            filltempl2("@D",NULL,tst1);
            fputs(tst1,f);

            strcut++;
            f=testannounce(&strcut,&annpart,f,pktname,&mr,ann);
            if (f==NULL)
            {
              finishannounce(&mr,annstart,annend,arstart,arend,filepart);
              return;
            }
          }

          if ((lk!=0xFFFF) && (tempdesc!=NULL))
          {
            filltempl2("@D",(pchar)(tempdesc->data),tst1);
            fputs(tst1,f);
            tempdesc=tempdesc->next;
            while (tempdesc!=NULL)
            {
              strcpy(tst1,(pchar)(cr->data));
              filltempl2("@F",NULL,tst1);
              filltempl2("@S",NULL,tst1);
              filltempl2("@O",NULL,tst1);
              filltempl2("@L",NULL,tst1);
              filltempl2("@D",(pchar)(tempdesc->data),tst1);
              fputs(tst1,f);

              strcut++;
              f=testannounce(&strcut,&annpart,f,pktname,&mr,ann);
              if (f==NULL)
              {
                finishannounce(&mr,annstart,annend,arstart,arend,filepart);
                return;
              }
              
              tempdesc=tempdesc->next;
            }
          }

          if (lk==0xFFFF)
          {
            fputs(tst1,f);

            strcut++;
            f=testannounce(&strcut,&annpart,f,pktname,&mr,ann);
            if (f==NULL)
            {
              finishannounce(&mr,annstart,annend,arstart,arend,filepart);
              return;
            }
          }

          cr=cr->next;
        }                                         // while (cr!=NULL)
      }                                           // if (ttic->bad==good)

      temptics=temptics->next;
    }                                             // while (temptics!=NULL)

    allnum+=fnum;
    allsize+=fsize;

    cr=arend;
    while (cr!=NULL)
    {
      strcpy(tst1,(pchar)(cr->data));
      filltempl2("@AREA",((parea)(tempareas->data))->area,tst1);
      filltempl2("@DESC",((parea)(tempareas->data))->desc,tst1);
      whl(fnum,tst2,10);
      filltempl2("@NUMB",tst2,tst1);
      whlsc(fsize,tst2);
      filltempl2("@SIZE",tst2,tst1);
      fputs(tst1,f);

      strcut++;
      f=testannounce(&strcut,&annpart,f,pktname,&mr,ann);
      if (f==NULL)
      {
        finishannounce(&mr,annstart,annend,arstart,arend,filepart);
        return;
      }

      cr=cr->next;
    }

    tempareas=tempareas->next;
  }                                               // while (tempareas!=NULL)

  // запишем конец анонса
  strcpy(tst3,"DM Tic ");
  strcat(tst3,vernum);
  strcat(tst3,"-");
  strcat(tst3,osver);

  cr=annend;
  while (cr!=NULL)
  {
    strcpy(tst1,(pchar)(cr->data));
    filltempl2("@STATION",config.station,tst1);
    filltempl2("@VER",tst3,tst1);
    whl(allnum,tst2,10);
    filltempl2("@FNUMB",tst2,tst1);
    whlsc(allsize,tst2);
    filltempl2("@FSIZE",tst2,tst1);
    fputs(tst1,f);

    strcut++;
    f=testannounce(&strcut,&annpart,f,pktname,&mr,ann);
    if (f==NULL)
    {
      finishannounce(&mr,annstart,annend,arstart,arend,filepart);
      return;
    }

    cr=cr->next;
  }

  myfclose(f);

  if (annpart==1) createpacket(mr,"DMTANN.$$$",pktname,ann->area,ann->password,ann->fake);
  else add2pkt(mr,"DMTANN.$$$",pktname,ann->area);

  closepkt(pktname);
  remove("DMTANN.$$$");
  finishannounce(&mr,annstart,annend,arstart,arend,filepart);
}

void announce2file()
// анонсиpyет пpишедшие файлы в текстовый файл
{
  FILE *f;
  char tst1[512],
       tst2[512],
       tst3[512];

  pchar tempstr;

  pcollect annstart,
           annend,
           arstart,
           arend,
           filepart,
           cr,
           tempareas,
           tempdesc,
           temptics;

  dword annpart=1;
  dword fnum=0;
  dword fsize=0;
  dword allnum=0;
  dword allsize=0;

  pticrec ttic;

  dword kl,
        lk;

  if (config.annfile==NULL) return;

  // А есть ли вообще файлы для анонса?
  kl=1;
  tempareas=areas;
  while(tempareas!=NULL)
  {
    temptics=((parea)(tempareas->data))->tics;
    kl=1;

    while (temptics!=NULL)
    {
      if (((pticrec)(temptics->data))->bad==good)
      {
        kl=0;
        break;
      }
      temptics=temptics->next;
    }
    if (kl==0) break;
    tempareas=tempareas->next;
  }

  if (kl) return;

  annstart=NULL;
  annend=NULL;
  arstart=NULL;
  arend=NULL;
  filepart=NULL;

  cr=annstart;
  kl=1;

  // Читаем шаблон анонса

  mychdir(selfpath);

  f=fopen("templates/announce.tpl","rt");
  if (f==NULL)
  {
    write2log(errchar,3,0,"templates/announce.tpl",strerror(errno));
    return;
  }

  while (fgets(tst1,250,f)!=NULL)
  {
    if (strcmp(tst1,">---<\n")==0)
    {
      cr=arstart;
      kl=2;
      continue;
    }
    if (strcmp(tst1,">***<\n")==0)
    {
      cr=filepart;
      kl=3;
      continue;
    }
    if (strcmp(tst1,"<***>\n")==0)
    {
      cr=arend;
      kl=4;
      continue;
    }
    if (strcmp(tst1,"<--->\n")==0)
    {
      cr=annend;
      kl=5;
      continue;
    }

    strmalcpy(&tempstr,tst1);
    if (cr==NULL)
    {
      newcollect(&cr,tempstr);
      switch (kl)
      {
        case 1: annstart=cr;
                break;
        case 2: arstart=cr;
                break;
        case 3: filepart=cr;
                break;
        case 4: arend=cr;
                break;
        case 5: annend=cr;
                break;
        default: break;
      }
    }
    else addcollect2end(cr,tempstr);
  }
  myfclose(f);

  // Записываем сам анонс

  f=myfopen(config.annfile,"a+t");
  if (f==NULL)
  {
    write2log(errchar,3,0,config.annfile,strerror(errno));
    return;
  }

  // Запись начальной части
  strcpy(tst3,"DM Tic ");
  strcat(tst3,vernum);
  strcat(tst3,"-");
  strcat(tst3,osver);
  cr=annstart;
  while (cr!=NULL)
  {
    strcpy(tst1,(pchar)(cr->data));
    filltempl2("@VER",tst3,tst1);
    filltempl2("@STATION",config.station,tst1);
    fputs(tst1,f);
    cr=cr->next;
  }

  // Запись основной инфоpмации
  tempareas=areas;
  while(tempareas!=NULL)
  {
    // пpовеpим, есть ли в области, что анонсиpовать
    temptics=((parea)(tempareas->data))->tics;
    kl=1;

    while (temptics!=NULL)
    {
      if (((pticrec)(temptics->data))->bad==good)
      {
        kl=0;
        break;
      }
      temptics=temptics->next;
    }
    if (kl)
    {
      tempareas=tempareas->next;
      continue;
    }

    temptics=((parea)(tempareas->data))->tics;

    // Запишем заголовок для области
    cr=arstart;
    while (cr!=NULL)
    {
      strcpy(tst1,(pchar)(cr->data));
      filltempl2("@AREA",((parea)(tempareas->data))->area,tst1);
      filltempl2("@DESC",((parea)(tempareas->data))->desc,tst1);
      fputs(tst1,f);

      cr=cr->next;
    }

    fnum=0;
    fsize=0;

    while (temptics!=NULL)
    {
      ttic=(pticrec)(temptics->data);

      if (ttic->bad==good)
      {
        fnum++;
        fsize+=ttic->filesize;

        tempdesc=ttic->desc;
        if (ttic->newdesc!=NULL) tempdesc=ttic->newdesc;

        // Запишем файлик в анонс
        cr=filepart;
        while (cr!=NULL)
        {
          strcpy(tst1,(pchar)(cr->data));

          whlsc(ttic->filesize,tst2);
          filltempl2("@S",tst2,tst1);
          addr2str(ttic->origin,tst2);
          filltempl2("@O",tst2,tst1);
          addr2str(ttic->from,tst2);
          filltempl2("@L",tst2,tst1);
          strcpy(tst2,ttic->filename);
          if (config.lowfname) locasestr(tst2);
          filltempl2("@F",tst2,tst1);

          lk=posstr(tst1,"@D");
          if ((lk!=0xFFFF) && (tempdesc==NULL))
          {
            filltempl2("@D",NULL,tst1);
            fputs(tst1,f);

          }

          if ((lk!=0xFFFF) && (tempdesc!=NULL))
          {
            filltempl2("@D",(pchar)(tempdesc->data),tst1);
            fputs(tst1,f);
            tempdesc=tempdesc->next;
            while (tempdesc!=NULL)
            {
              strcpy(tst1,(pchar)(cr->data));
              filltempl2("@F",NULL,tst1);
              filltempl2("@S",NULL,tst1);
              filltempl2("@O",NULL,tst1);
              filltempl2("@L",NULL,tst1);
              filltempl2("@D",(pchar)(tempdesc->data),tst1);
              fputs(tst1,f);

              tempdesc=tempdesc->next;
            }
          }

          if (lk==0xFFFF) fputs(tst1,f);

          cr=cr->next;
        }                                         // while (cr!=NULL)
      }                                           // if (ttic->bad==good)

      temptics=temptics->next;
    }                                             // while (temptics!=NULL)

    allnum+=fnum;
    allsize+=fsize;

    cr=arend;
    while (cr!=NULL)
    {
      strcpy(tst1,(pchar)(cr->data));
      filltempl2("@AREA",((parea)(tempareas->data))->area,tst1);
      filltempl2("@DESC",((parea)(tempareas->data))->desc,tst1);
      whl(fnum,tst2,10);
      filltempl2("@NUMB",tst2,tst1);
      whlsc(fsize,tst2);
      filltempl2("@SIZE",tst2,tst1);
      fputs(tst1,f);

      cr=cr->next;
    }

    tempareas=tempareas->next;
  }                                               // while (tempareas!=NULL)


  // запишем конец анонса
  strcpy(tst3,"DM Tic ");
  strcat(tst3,vernum);
  strcat(tst3,"-");
  strcat(tst3,osver);
  cr=annend;
  while (cr!=NULL)
  {
    strcpy(tst1,(pchar)(cr->data));
    filltempl2("@VER",tst3,tst1);
    filltempl2("@STATION",config.station,tst1);
    whl(allnum,tst2,10);
    filltempl2("@FNUMB",tst2,tst1);
    whlsc(allsize,tst2);
    filltempl2("@FSIZE",tst2,tst1);
    fputs(tst1,f);

    cr=cr->next;
  }

  myfclose(f);

  clearcollect(annstart,free);
  clearcollect(arstart,free);
  clearcollect(annend,free);
  clearcollect(arend,free);
  clearcollect(filepart,free);
}

// Записать TIC файлы для отложенного анонса
void writeanntics()
{
  FILE *fp;
  char tst1[256],
       tst2[256],
       tst3[128],
       tst4[128];

  pticrec ttic;
  pcollect tempareas, 
           tempdesc,
           temptics;

  if (config.annticpath==NULL) return;
  write2log(workchar,1,80);

  mychdir(config.annticpath);

  tempareas=areas;
  while (tempareas!=NULL)
  {
    temptics=((parea)(tempareas->data))->tics;

    while (temptics!=NULL)
    {
      ttic=(pticrec)(temptics->data);
      if (ttic->bad!=good)
      {
        temptics=temptics->next;
        continue;
      }

      tst1[0]=0;
      tst2[0]=0;

      newticname(tst1);
      fp=myfopen(tst1,"wt");
      if (fp==NULL) break;

      whl(ttic->crc,tst1,16);
      whl(ttic->filesize,tst2,10);
      padleft(tst1,'0',8);

      addr2str(ttic->from,tst3);
      addr2str(ttic->origin,tst4);

      fprintf(fp,"From %s\nArea %s\nFile %s\nOrigin %s\nSize %s\nCrc %s\n",
                tst3,
                ttic->area,
                ttic->filename,
                tst4,
                tst2,
                tst1);

      tempdesc=NULL;
      if (ttic->desc!=NULL)    tempdesc=ttic->desc;
      if (ttic->newdesc!=NULL) tempdesc=ttic->newdesc;

      while (tempdesc!=NULL)
      {
        fprintf(fp,"Desc %s\n",(pchar)(tempdesc->data));

        tempdesc=tempdesc->next;
      }

      myfclose(fp);

      temptics=temptics->next;
    }
    tempareas=tempareas->next;
  }
}


// Создать отложенный анонс
void maketicannounce()
{
  struct find_t dirinfo;
  pticrec ttic;
  parea area;
  pcollect cr;
  dword rc,checkread;

  if (config.annticpath==NULL) return;

  write2log(workchar,1,81);

  mychdir(config.annticpath);

  #ifndef _MSC_VER
  rc=_dos_findfirst("*.TIC",_A_NORMAL,&dirinfo);
  while (!rc)
  {
    ttic=malloc(sizeof(struct ticrec));
    checkread=readtic(dirinfo.name,ttic);
    if (checkread==0xFF2)
    {
      write2log(errchar,0,86);
      _dos_findclose(&dirinfo);
      freetic(ttic);
      return;
    }
    if (checkread!=0)
    {
      freetic(ttic);
      rc=_dos_findnext(&dirinfo);
      continue;
    }

    area=getarea(ttic->area);
    if (area!=NULL)
    {
      if (area->tics==NULL) newcollect(&(area->tics),ttic);
      else addcollect2end(area->tics,ttic);
    }

    rc=_dos_findnext(&dirinfo);
  }
  #if defined(__OS2__) || defined(__NT__) || defined(DMTIC_POSIX)
  _dos_findclose(&dirinfo);
  #endif

  #else
  rc=_findfirst("*.TIC",&dirinfo);
  while (!rc)
  {
    if (dirinfo.attrib!=_A_NORMAL)
    {
      rc=_findnext(rc,&dirinfo);
      continue;
    }

    ttic=malloc(sizeof(struct ticrec));
    checkread=readtic(dirinfo.name,ttic);
    if (checkread==0xFF2)
    {
      write2log(errchar,0,86);
      return;
    }
    if (checkread!=0)
    {
      freetic(ttic);
      rc=_findnext(rc,&dirinfo);
      continue;
    }

    area=getarea(ttic->area);
    if (area!=NULL)
    {
      if (area->tics==NULL) newcollect(&(area->tics),ttic);
      else addcollect2end(area->tics,ttic);
    }

    rc=_findnext(rc,&dirinfo);
  }
  _findclose(rc);
  #endif

  cr=announce;
  while (cr!=NULL)
  {
    announcefiles((pannounce)(cr->data));
    cr=cr->next;
  }

  if (config.annfile!=NULL) announce2file();

  mychdir(config.annticpath);
  removealltics(0);
}

#endif