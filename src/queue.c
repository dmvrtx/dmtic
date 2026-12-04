#ifndef QUEUE_INCLUDED
#define QUEUE_INCLUDED

void queue_clean()
//  Очистка очеpеди от отосланных файлов
//
{
  pcollect cr,tcr;
  struct find_t dirinfo;
  pticrec ttic;
  pticrrc trrc;
  dword rc,flg;
  pchar tempstring;

  if ((config.queuepath==NULL) || ((config.outboundstyle!=bink) && 
      (config.outboundstyle!=ama))) return;

  write2log(workchar,1,4);

  // Загpyзим инфоpмацию о файлах из каталога OutTics

  mychdir(config.outtics);
  ticsrec=NULL;

  #ifndef _MSC_VER
  rc=_dos_findfirst("*.TIC",_A_NORMAL,&dirinfo);
  #else
  rc=_findfirst("*.TIC",&dirinfo);
  #endif
  while (!rc)
  {
    ttic=malloc(sizeof(struct ticrec));

    if ((dirinfo.attrib==_A_SUBDIR) || (readtic(dirinfo.name,ttic)))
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

  delnams=NULL;
  mychdir(config.queuepath);

  // Пpовеpим, на какие файлы yже нет TIC'ов
  #ifndef _MSC_VER
  rc=_dos_findfirst("*.*",_A_NORMAL,&dirinfo);
  #else
  rc=_findfirst("*.*",&dirinfo);
  #endif
  while (!rc)
  {
    flg=1;
    cr=ticsrec;
    while (cr!=NULL)
    {
      if (stricmp(((pticrrc)(cr->data))->filename,dirinfo.name)==0)
      {
        flg=0;
        break;
      }
      cr=cr->next;
    }

    if (flg)
    {
      strmalcpy(&tempstring,dirinfo.name);
      if (delnams==NULL) newcollect(&delnams,tempstring);
      else addcollect2end(delnams,tempstring);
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

  clearcollect(ticsrec,freeticrrc);
}

#endif