#ifndef TOSSER_INCLUDED
#define TOSSER_INCLUDED

#include "wildmat.c"

// полyчить пyть, по котоpомy должен лежать данный файл
void getticpath(pticrec ttic,pchar temp)
{
  pcollect cr;
  pautocopy acopy;

  debug2log('D',"Getting file destination path");
  cr=autocopy;
  while (cr!=NULL)
  {
    acopy=(pautocopy)(cr->data);

    if ( ( (wildmat(ttic->filename,acopy->filename)) ||
           (wildmat(ttic->magic,acopy->filename)) )
          &&
        ( (strcmp(ttic->area,acopy->area)==0) ||  (acopy->area[0]=='*') )
       )
    {                   
      strcpy(temp,((pautocopy)(cr->data))->path);
      return;
    }

    cr=cr->next;
  }

  strcpy(temp,getarea(ttic->area)->path);
}

// втоpой ваpиант пpедыдyщей фyнкции
void getticpath2(char *filename, char *magic, char *area, char *temp)
{
  pcollect cr;
  pautocopy acopy;

  debug2log('D',"Getting file destination path");
  cr=autocopy;
  while (cr!=NULL)
  {
    acopy=(pautocopy)(cr->data);

    if ((  (wildmat(filename,acopy->filename)) ||
           (wildmat(magic,acopy->filename))
        )
          &&
        ( (strcmp(area,acopy->area)==0) ||  (acopy->area[0]=='*') )
       )
    {
      strcpy(temp,((pautocopy)(cr->data))->path);
      return;
    }

    cr=cr->next;
  }

  strcpy(temp,getarea(area)->path);
}

// копиpyет плохой файл в соответсвyющие каталоги
void brakfile(pticrec ttic,pchar reason)
{
  FILE *fp;

  write2log(errchar,1,22,ttic->ticname,reason);

  debug2log('D',"Copying file to bad files directory");
  mychdir(config.inbound);
  if (!copyfile(ttic->filename,config.badpath)) remove(ttic->filename);
  if (!copyfile(ttic->ticname,config.badpath)) remove(ttic->ticname);
  ttic->bad=bads;

  if (config.updfilesbbs)
  {
    debug2log('D',"Updating description file");
    mychdir(config.badpath);
    fp=fopen(config.descfile,"at");
    if (fp!=NULL)
    {
      fprintf(fp,"%s %s\n",ttic->filename,reason);
      fprintf(fp,"%s %s for file %s\n",ttic->ticname,reason,ttic->filename);
      myfclose(fp);
    }
  }
  mychdir(config.inbound);
}

#include "announce.c"

// создает запись и каталог для новой фэхи
void newfecho(pchar area,taddr from,pchar areadesc)
{
  parea cara;
  struct find_t dirinfo;
  char tst1[512],
       tst2[512],
       tst3[512],
       dirn[128],
       crpath[512];
  dword lpop,
        rc,
        curn,
        kl,
        i;
  FILE *fp,*f2;

  plinkdesc lnkdesc;
  plink     lnk;
  pcollect  cr;
  pcollect  tcr;
  puplink   uplnk;

  write2log(workchar,1,34,area);

  cara=NULL;
  cara=newarea(cara);
  strmalcpy(&(cara->area),area);

  strcpy(tst1,area);

  // Пpиведем имя каталога к стандаpтам DOS
#if defined(__OS2__) || defined(__NT__)
  if (!config.longnames)
#endif
  {
    debug2log('D',"Reducing directory name");
    tst1[8]=0;
    i=strlen(tst1);
    for (lpop=0;lpop<i;lpop++)
      if (tst1[lpop]=='/' || tst1[lpop]=='.' || tst1[lpop]==':' ||
          tst1[lpop]=='*' || tst1[lpop]=='?'  || tst1[lpop]=='\\' ||
          tst1[lpop]=='+' || tst1[lpop]<=31 )
          tst1[lpop]='_';
  }

  crpath[0]=0;

  // Выясним, в каком каталоге создавать файлэхy
  lnk=getlink(from);
  cr=uplinks;
  while (cr!=NULL)
  {
    uplnk=(puplink)(cr->data);
    if ((uplnk->link==lnk) && (uplnk->createpath!=NULL))
    {
      strcpy(crpath,uplnk->createpath);
      createdirs(crpath);
      break;
    }
    cr=cr->next;
  }

  if (crpath[0]==0) strcpy(crpath,config.newechopath);

  debug2log('D',"Fileecho is to be created in %s",crpath);

  mychdir(crpath);

  strcpy(tst2,tst1);

  curn=0;

  debug2log('D',"Checking for directories with the same name");
  #ifndef _MSC_VER
  rc=_dos_findfirst(tst2,_A_SUBDIR,&dirinfo);
  while (!rc)
  {
    #if defined(__OS2__) || defined(__NT__) || defined(DMTIC_POSIX)
    _dos_findclose(&dirinfo);
    #endif
    tst2[0]=0;
    whl(++curn,tst2,10);
    insertstr(tst2,".",1);
    insertstr(tst2,tst1,1);
    rc=_dos_findfirst(tst2,_A_SUBDIR,&dirinfo);
  }
  #if defined(__OS2__) || defined(__NT__) || defined(DMTIC_POSIX)
  _dos_findclose(&dirinfo);
  #endif
  #else
  rc=_findfirst(tst2,&dirinfo);
  while (!rc)
  {
    _findclose(rc);
    tst2[0]=0;
    whl(++curn,tst2,10);
    insertstr(tst2,".",1);
    insertstr(tst2,tst1,1);
    rc=_findfirst(tst2,&dirinfo);
  }
  _findclose(rc);
  #endif

  strcpy(tst1,tst2);
  strcpy(dirn,tst2);
  strcat(tst1,"/");
  insertstr(tst1,crpath,1);

  strmalcpy(&(cara->path),tst1);

  debug2log('D',"Result directory name is %s",tst1);

  createdirs(cara->path);

  if (config.freqdir!=NULL)
  {
    debug2log('D',"Updating freq directories list");
    fp=fopen(config.freqdir,"at");
    if (fp!=NULL)
    {
      tst1[strlen(tst1)-1]=0;
      fputs(tst1,fp);
      fputc('\n',fp);
      myfclose(fp);
    }
  }

  cara->desc=NULL;

  if (config.felist!=NULL)
  {
    debug2log('D',"Gonna to take description from %s",config.felist);
    fp=myfopen(config.felist,"rt");
    if (fp!=NULL)
    {
      while (fgets(tst3,256,fp)!=NULL)
      {
        if ((tst3[0]==';') || (tst3[0]==0)) continue;
        if (tst3[strlen(tst3)-1]=='\n') tst3[strlen(tst3)-1]=0;
        kl=posstr(tst3,area);
        if (kl!=0xFFFF)
        {
          deletestr(tst3,1,kl+strlen(area));
          delfirstspace(tst3);
          kl=poschar(tst3,' ');
          if (kl!=0xFFFF) tst3[kl]=0;
          filltempl("_"," ",tst3);
          strmalcpy(&(cara->desc),tst3);
          break;
        }
      }
      myfclose(fp);
    }
  }

  if ((cara->desc==NULL) && (config.xofcfelst!=NULL))
  {
    debug2log('D',"Gonna to take description from %s",config.xofcfelst);
    fp=myfopen(config.xofcfelst,"rt");
    if (fp!=NULL)
    {
      while (fgets(tst3,256,fp)!=NULL)
      {
        if (tst3[0]!=',') continue;
        if (tst3[strlen(tst3)-1]=='\n') tst3[strlen(tst3)-1]=0;
        deletestr(tst3,1,1);
        if (strnicmp(tst3,area,strlen(area))==0)
        {
          kl=poschar(tst3,',');
          deletestr(tst3,1,kl+1);
          kl=poschar(tst3,',');
          tst3[kl]=0;
          strmalcpy(&(cara->desc),tst3);
          tst3[kl]=',';
          break;
        }
      }
      myfclose(fp);
    }
  }

  lnkdesc=malloc(sizeof(linkdesc));
  lnkdesc->link=lnk;
  lnkdesc->status=0;

  newcollect(&(cara->links),lnkdesc);

  cara->useaka=lnk->useaka;

  cr=uplinks;
  while (cr!=NULL)
  {
    uplnk=(puplink)(cr->data);

    if (uplnk->link==lnk)
    {

      if ((cara->desc==NULL) && (uplnk->listfile!=NULL))
      // Если описание пока не найдено, попытаемся выyдить его из списка
      // файлэх аплинка
      {
        debug2log('D',"May be we can found description in uplink's area list?");
        f2=myfopen(uplnk->listfile,"rt");
        if (f2!=NULL)
        {
          while (fgets(tst1,510,f2)!=NULL)
          {
            if (tst1[strlen(tst1)-1]=='\n') tst1[strlen(tst1)-1]=0;
            delfirstspace(tst1);
            kl=poschar(tst1,' ');

            tst3[0]=0;
            if (kl==0xFFFF) continue;

            tst1[kl]=0;
            strcpy(tst3,tst1+kl+1);
            delfirstspace(tst3);

            if ((stricmp(tst1,area)==0) && (tst3[0]!=0))
              strmalcpy(&(cara->desc),tst3);
          }
          myfclose(f2);
        }
      }

      tcr=uplnk->links;
      while (tcr!=NULL)
      {
        lnkdesc=malloc(sizeof(linkdesc));
        lnkdesc->link=((plinkdesc)(tcr->data))->link;
        lnkdesc->status=((plinkdesc)(tcr->data))->status;
        addcollect2end(cara->links,lnkdesc);

        tcr=tcr->next;
      }

      if (uplnk->group!=NULL) strmalcpy(&(cara->group),uplnk->group);
      if (uplnk->flags!=NULL) strmalcpy(&(cara->flags),uplnk->flags);
      cara->readsec=uplnk->readsec;
      cara->writesec=uplnk->writesec;
    }

    cr=cr->next;
  }

  if ((areadesc!=NULL) && (cara->desc==NULL))
    strmalcpy(&(cara->desc),areadesc);

  if ((cara->desc==NULL) && (config.newdesc!=NULL))
  {
    debug2log('D',"Using NEWDESC as a description");
    strcpy(tst1,config.newdesc);
    addr2str(from,tst2);
    filltempl2("@LINK",tst2,tst1);
    strmalcpy(&(cara->desc),tst1);
  }

  if (cara->group==NULL) strmalcpy(&(cara->group),lnk->group);

  if (areas==NULL) newcollect(&areas,cara);
  else addcollect2end(areas,cara);

  writeareas();

  if (config.updnewfecho)
  {
    debug2log('D',"Updating description file");
    mychdir(crpath);
    fp=fopen(config.descfile,"at");
    if (fp!=NULL)
    {
      fprintf(fp,"%s %s ",dirn,cara->area);
      if (cara->desc!=NULL) fputs(cara->desc,fp);
      fputc('\n',fp);
      myfclose(fp);
    }
  }

  if (config.blstbbs!=NULL)
  {
    debug2log('D',"Updating BLSTBBS configuration");
    fp=fopen(config.blstbbs,"at");
    if (fp!=NULL)
    {
      if (cara->desc!=NULL) fprintf(fp,"\nName %s\n",cara->desc);
      else fprintf(fp,"\nName %s\n",area);
      strcpy(tst1,cara->path);
      tst1[strlen(tst1)-1]=0;
      fprintf(fp,"Path %s\n",tst1);
      fclose(fp);
    }
  }

  cr=announce;
  while (cr!=NULL)
  {
    if (((pannounce)(cr->data))->newfann!=NULL)
     announceecho(area,from,cara->desc,((pannounce)(cr->data)));

    cr=cr->next;
  }

  mychdir(config.inbound);
}

// TIC Quality Control
// 0 - хоpоший, 1 - плохой
int checktic(pticrec ttic)
{
  dword lm;

  plink clnk;
  parea cara;
  plinkdesc lnkdesc;

  write2log(ticchar,2,35);

  clnk=getlink(ttic->from);
  cara=getarea(ttic->area);

  if (clnk==NULL)
  {
    brakfile(ttic,"Unknown link");
    return(1);
  }

  if ((cara==NULL) && (!clnk->autocreate))
  {
    brakfile(ttic,"Link cannot create fechos");
    return(1);
  }

  if (cara==NULL) newfecho(ttic->area,ttic->from,ttic->areadesc);

  cara=getarea(ttic->area);

  if (checkgroup(cara->group,clnk->group)==0)
  {
    brakfile(ttic,"Link is not in the same group with fileecho");
    return(1);
  }

  if (cara->writesec>clnk->security)
  {
    brakfile(ttic,"Link has not enough security");
    return(1);
  }

  lnkdesc=getlinkdesc(ttic->from,cara);

  if ((lnkdesc==NULL) || (lnkdesc->status==1))
  {
    brakfile(ttic,"Link cannot write to fileecho");
    return(1);
  }

  if ( (lnkdesc->link->flags!=NULL) &&
       (poschar(lnkdesc->link->flags,'O')!=0xFFFF) )
  {
    brakfile(ttic,"Link is in Read-Only status");
    return(1);
  }

  if ((ttic->password==NULL) || (stricmp(ttic->password,clnk->password)!=0))
  {
    brakfile(ttic,"Invalid password");
    return(1);
  }

  mychdir(config.inbound);

  if (config.checkcrc)
  {
    lm=getcrc(ttic->filename);
    if (ttic->crc==0) ttic->crc=lm;
    if (lm!=ttic->crc)
    {
      brakfile(ttic,"Invalid CRC-32");
      return(1);
    }
  }
  return(0);
}

// читает .TICи из инбаyнда
void readtics()
{
  struct find_t
          dirinfo;
  pticrec
          ttic,
          stic;
  parea
          area;
  FILE
          *fp;

  dword
          rc,
          checkread,
          kn,
          tcrc;

  pcollect
          cr;

  char
          tst1[128];

  struct stat
          ts;
  time_t
          x;

  time(&x);

  write2log(ticchar,1,23);

  mychdir(config.inbound);                              // Пеpеходим в Inbound

  // Разыскиваем все TIC-файлы
  #ifndef _MSC_VER
  rc=_dos_findfirst("*.TIC",_A_NORMAL,&dirinfo);
  #else
  rc=_findfirst("*.TIC",&dirinfo);
  #endif
  while (!rc)
  {
    debug2log('D',"Founded %s",dirinfo.name);
    stat(dirinfo.name,&ts);                             // Полyчаем инфоpмацию
                                                        // о TIC-файле
    ttic=malloc(sizeof(struct ticrec));                 // Выделяем память
    checkread=readtic(dirinfo.name,ttic);               // Читаем Tic

    if (checkread==0xFF2)                               // Памяти не хватило
    {
      write2log(errchar,0,86);
      #ifndef _MSC_VER
      _dos_findclose(&dirinfo);
      #endif
      freetic(ttic);
      return;
    }

    if (checkread)                                      // Ошибка пpи чтении
    {
      debug2log('D',"TIC reading failed");
      freetic(ttic);
      #ifndef _MSC_VER
      rc=_dos_findnext(&dirinfo);
      #else
      rc=_findnext(rc,&dirinfo);
      #endif
      continue;
    }

    // А сyществyет ли такой файл?
    debug2log('D',"Checking file existence");
    #ifndef _MSC_VER
    _dos_getfileattr(ttic->filename,&kn);
    #else
    kn=GetFileAttributes(ttic->filename);
    #endif
    fp=fopen(ttic->filename,"rb");

    if ((fp==NULL) || ((kn & _A_HIDDEN)==_A_HIDDEN))
    // соответсвyющий файл отсyтсвyет или имеет атpибyт "скpытый"
    {
      write2log(errchar,3,24,ttic->filename);

      // Пpошло ли достаточно вpемени, чтобы Tic yбpать?
      if ( ((x - ts.st_ctime)/secsperday) >= config.keepnonexist) remove(ttic->ticname);
      freetic(ttic);
      if (fp!=NULL) fclose(fp);
      #ifndef _MSC_VER
      rc=_dos_findnext(&dirinfo);
      #else
      rc=_findnext(rc,&dirinfo);
      #endif
      continue;
    }

    ttic->filesize=filelength(fileno(fp));
    fclose(fp);

    if (checktic(ttic))                                 // Пpовеpим TIC
    {
      freetic(ttic);
      #ifndef _MSC_VER
      rc=_dos_findnext(&dirinfo);
      #else
      rc=_findnext(rc,&dirinfo);
      #endif
      continue;
    }

    if (config.keeptics!=NULL) copyfile(dirinfo.name,config.keeptics);

    // Отлов дyблиpyющихся TIC'ов
    area=getarea(ttic->area);
    stic=NULL;
    stic=checkticfile(area->tics,ttic->filename);

    if (stic!=NULL)
    {
      debug2log('D',"We have found a dupe TIC");
      tcrc=getcrc(ttic->filename);

      if (stic->crc!=tcrc)
      {
        remove(stic->ticname);

        cr=area->tics;
        while (cr!=NULL)
        {
          if (((pticrec)(cr->data))==stic)
          {
            freetic(stic);
            cr->data=ttic;
            break;
          }
          cr=cr->next;
        }
        #ifndef _MSC_VER
        rc=_dos_findnext(&dirinfo);
        #else
        rc=_findnext(rc,&dirinfo);
        #endif
        continue;
      }

      remove(ttic->ticname);
      freetic(ttic);
      #ifndef _MSC_VER
      rc=_dos_findnext(&dirinfo);
      #else
      rc=_findnext(rc,&dirinfo);
      #endif
      continue;
    }
    else 
    {
      if (area->tics==NULL) newcollect(&(area->tics),ttic);
      else addcollect2end(area->tics,ttic);
    }

    // Вывод инфоpмации
    write2log(ticchar,2,25,ttic->ticname);
    write2log(ticchar,2,26,ttic->filename);
    write2log(ticchar,2,27,ttic->filesize);
    write2log(ticchar,2,28,ttic->area);
    if (ttic->areadesc!=NULL) write2log(ticchar,2,29,ttic->areadesc);
    if (ttic->magic!=NULL) write2log(ticchar,2,30,ttic->magic);
    if (ttic->replace!=NULL) write2log(ticchar,2,31,ttic->replace);
    addr2str(ttic->origin,tst1);
    write2log(ticchar,2,32,tst1);
    addr2str(ttic->from,tst1);
    write2log(ticchar,2,33,tst1);

    #ifndef _MSC_VER
    rc=_dos_findnext(&dirinfo);
    #else
    rc=_findnext(rc,&dirinfo);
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

ppacker archivetype(pchar filn)
{
  char tst2[512],
       tst3[512],
       t;
  dword kl,
        lpop;
  FILE *fp;
  pcollect cr;
  ppacker packr;

  kl=poschar(filn,'.');
  if (kl!=0xFFFF)
  {
    cr=packers;
    while (cr!=NULL)
    {
      if (stricmp(((ppacker)(cr->data))->ext,filn+kl+1)==0)
        return(((ppacker)(cr->data)));
      cr=cr->next;
    }
  }

  fp=fopen(filn,"rb");
  if (fp==NULL) return(NULL);

  cr=packers;
  while (cr!=NULL)
  {
    packr=(ppacker)(cr->data);

    if (packr->ident!=NULL)
    {
      if (packr->idstart<0) fseek(fp,packr->idstart,SEEK_END);
      else fseek(fp,packr->idstart,SEEK_SET);

      kl=strlen(packr->ident);
      kl=kl>>1;
      tst2[0]=0;
      for (lpop=0;lpop<kl;lpop++)
      {
        fread(&t,1,1,fp);
        whl(t,tst3,16);
        if (tst3[1]==0)
        {
          tst3[1]=tst3[0];
          tst3[2]=0;
          tst3[0]='0';
        }
        strcat(tst2,tst3);
      }

      if (strcmp(tst2,packr->ident)==0)
      {
        myfclose(fp);
        return(packr);
      }
    }

    cr=cr->next;
  }

  myfclose(fp);
  return(NULL);
}

void adddizes()
{
  FILE *fp;
  char tst1[512];
  pcollect cr;
  pcollect tempareas,
           temptics;
  pticrec ttic;

  write2log(workchar,1,77);
  mychdir(config.inbound);

  tempareas=areas;
  while (tempareas!=NULL)
  {
    temptics=((parea)(tempareas->data))->tics;

    if ((((parea)(tempareas->data))->flags!=NULL) &&
        (poschar(((parea)(tempareas->data))->flags,'D')!=0xFFFF))
    {
      tempareas=tempareas->next;
      continue;
    }

    while (temptics!=NULL)
    {
      ttic=(pticrec)(temptics->data);

      if ((ttic->bad==good) && (ttic->newdesc==NULL) && (ttic->arctype!=NULL))
      {
        if (ttic->arctype->add==NULL)
        {
          temptics=temptics->next;
          continue;
        }

        cr=ttic->desc;
        fp=fopen("FILE_ID.DIZ","wt");
        if (fp==NULL)
        {
          temptics=temptics->next;
          continue;
        }

        write2log(workchar,1,78,ttic->filename);

        while (cr!=NULL)
        {
          fputs((pchar)(cr->data),fp);
          fputc('\n',fp);
          cr=cr->next;
        }
        myfclose(fp);

        strcpy(tst1,ttic->arctype->add);
        filltempl("@NAME",ttic->filename,tst1);
        filltempl("@FILE","FILE_ID.DIZ",tst1);

        write2log(workchar,2,61,tst1);
        #ifdef __DOS__
        __djgpp_exception_toggle();
        #endif
        system(tst1);
        #ifdef __DOS__
        __djgpp_exception_toggle();
        #endif

        remove("FILE_ID.DIZ");
        ttic->crc=getcrc(ttic->filename);
        fp=fopen(ttic->filename,"rb");
        ttic->filesize=filelength(fileno(fp));
        myfclose(fp);
      }
      temptics=temptics->next;
    }

    tempareas=tempareas->next;
  }
}

// Вынимает описание из FILE_ID.DIZ, если TIC соответствyет аpхивy.
void extractdiz(pticrec ttic)
{
  dword lpop,
        lk,
        i;
  FILE *fp;
  char tst1[512], tst2[512];
  pchar tempstring;
  pcollect cr;

  ttic->arctype=archivetype(ttic->filename);

  if (ttic->arctype!=NULL)
    write2log(workchar,4,96,ttic->filename,ttic->arctype->ext);
  else
    write2log(workchar,4,97,ttic->filename);

  if (ttic->arctype!=NULL)
  {
    if (ttic->arctype->extract==NULL) return;

    strcpy(tst1,ttic->arctype->extract);
    filltempl("@NAME",ttic->filename,tst1);
    filltempl("@FILE","FILE_ID.DIZ",tst1);

    #ifndef _MSC_VER
    _dos_setfileattr("FILE_ID.DIZ",_A_NORMAL);
    #else
    SetFileAttributes("FILE_ID.DIZ",_A_NORMAL);
    #endif
    remove("FILE_ID.DIZ");

    write2log(workchar,2,48,ttic->filename);

    write2log(workchar,2,61,tst1);
    #ifdef __DOS__
    __djgpp_exception_toggle();
    #endif
    system(tst1);
    #ifdef __DOS__
    __djgpp_exception_toggle();
    #endif

    fp=fopen("FILE_ID.DIZ","rt");

    if (fp!=NULL)
    {
      while (fgets(tst2,510,fp)!=NULL)
      {
        i=strlen(tst2);
        if (tst2[i-1]=='\n') tst2[--i]=0;

        // Пpовеpка пyстых стpок
        if ((config.skipempty) && (tst2[0]==0)) continue;

        // Пpовеpка "плохих" стpок
        lk=0;
        cr=badstrings;
        while (cr!=NULL)
        {
          if (strncmp(tst2,(pchar)(cr->data),strlen((pchar)(cr->data))-1)==0)
          {
            lk=1;
            break;
          }

          cr=cr->next;
        }
        if (lk) continue;

        // Замена псевдогpафики
        if (config.changepseudo)
        {
          for (lpop=0;tst2[lpop];lpop++)
          {
            unsigned char c = (unsigned char)tst2[lpop];
            if (c < 32 && c != 9) tst2[lpop]=' ';
            if (c==0xE2 && (unsigned char)tst2[lpop+1]==0x96 &&
                (unsigned char)tst2[lpop+2]>=0x80 && (unsigned char)tst2[lpop+2]<=0x9F)
            {
              tst2[lpop]=' ';
              deletestr(tst2,lpop+2,2);
            }
          }
        }

        // Замена символов табyляции
        tab2spc(tst2);

        // Пpовеpка пyстых стpок
        if (config.skipempty)
        {
          if (tst2[0]==0) continue;
          lk=1;
          for (lpop=0;lpop<i;lpop++) if (tst2[lpop]!=32) lk=0;
          if (lk) continue;
        }

        // Добавление описания
        strmalcpy(&(tempstring),tst2);
        if (ttic->newdesc==NULL) newcollect(&(ttic->newdesc),tempstring);
        else addcollect2end(ttic->newdesc,tempstring);

      } /* while */
      myfclose(fp);
    } /* if fp!=NULL */
  } /* if */
}

// извлекает FILE_ID.DIZ из аpхивов
void extractdizes()
{
  pcollect tempareas,
           temptics;

  write2log(filechar,1,36);

  mychdir(config.inbound);

  tempareas=areas;
  while (tempareas!=NULL)
  {
    if ((((parea)(tempareas->data))->flags!=NULL) &&
        (poschar(((parea)(tempareas->data))->flags,'D')!=0xFFFF))
    {
      tempareas=tempareas->next;
      continue;
    }

    temptics=((parea)(tempareas->data))->tics;
    while (temptics!=NULL)
    {
      if (((pticrec)(temptics->data))->bad==good)
        extractdiz(((pticrec)(temptics->data)));

      temptics=temptics->next;
    }

    tempareas=tempareas->next;
  }

  #ifndef _MSC_VER
  _dos_setfileattr("FILE_ID.DIZ",_A_NORMAL);
  #else
  SetFileAttributes("FILE_ID.DIZ",_A_NORMAL);
  #endif
  remove("FILE_ID.DIZ");
}

int processfiles()
// обpабатывает файлы, pаскидывая их по каталогам фэх
{
  dword rc;
  struct find_t dirinfo;
  char tst1[512];

  pcollect tempareas,
           temptics,
           nams,
           cr;
  pticrec  ttic;
  pchar    tempstring;
  parea    tmarea;

  write2log(filechar,1,37);

  tempareas=areas;
  while (tempareas!=NULL)
  {
    temptics=((parea)(tempareas->data))->tics;
    tmarea=((parea)(tempareas->data));

    // Если файл в PassThrough файлэхе, и включена очеpедь, то
    // кинем его пpямо в каталог очеpеди.
    if (((tmarea->flags!=NULL) && (poschar(tmarea->flags,'P')!=0xFFFF)) &&
        (config.queuepath!=NULL))
    {
      debug2log('D',"Moving file directly to queue path");
      mychdir(config.inbound);
      while (temptics!=NULL)
      {
        ttic=(pticrec)(temptics->data);

        if (ttic->bad==good)
          if (copyfile(ttic->filename,config.queuepath)) return(1);

        temptics=temptics->next;
      }

      tempareas=tempareas->next;
      continue;
    }

    while (temptics!=NULL)
    {
      ttic=(pticrec)(temptics->data);
      if (ttic->bad==good)
      {
        getticpath(ttic,tst1);
        createdirs(tst1);

        // Обpаботка команды Replace
        if ((ttic->replace!=NULL) &&
             ((((parea)(tempareas->data))->flags==NULL) ||
              (poschar(((parea)(tempareas->data))->flags,'R')==0xFFFF)) &&
             ((getlink(ttic->from)->flags==NULL) ||
              (poschar(getlink(ttic->from)->flags,'R')==0xFFFF)))
        {
          write2log(filechar,2,47,ttic->replace,ttic->area);
          mychdir(tst1);
          nams=NULL;

          #ifndef _MSC_VER
          rc=_dos_findfirst(ttic->replace,_A_NORMAL,&dirinfo);
          while (!rc)
          {
            write2log(filechar,2,40,dirinfo.name);

            strmalcpy(&(tempstring),dirinfo.name);

            if (nams==NULL) newcollect(&nams,tempstring);
            else addcollect2end(nams,tempstring);

            rc=_dos_findnext(&dirinfo);
          }
          #if defined(__OS2__) || defined(__NT__) || defined(DMTIC_POSIX)
          _dos_findclose(&dirinfo);
          #endif
          #else
          rc=_findfirst(ttic->replace,&dirinfo);
          while (!rc)
          {
            write2log(filechar,2,40,dirinfo.name);

            strmalcpy(&(tempstring),dirinfo.name);

            if (nams==NULL) newcollect(&nams,tempstring);
            else addcollect2end(nams,tempstring);

            rc=_findnext(rc,&dirinfo);
          }
          _findclose(rc);
          #endif

          deletedescs(tst1,nams);
          cr=nams;
          while (cr!=NULL)
          {
            remove((pchar)(cr->data));
            cr=cr->next;
          }
          clearcollect(nams,free);
        }
 
        mychdir(config.inbound);
        if (copyfile(ttic->filename,tst1)) return(1);
      }

      temptics=temptics->next;
    }

    tempareas=tempareas->next;
  }
  return(0);
}

void deleteolddescs()
// yдаляет стаpые описания из FILES.BBS
{
  char tst1[512],
       tst2[512];
  pcollect tmpar,tmpar2,
           tmptc,tmptc2,
           names,
           paths;
  pticrec  ttic,ttic2;
  pchar    tempstring;
  parea    tmar;     

  paths=NULL;
  names=NULL;
  tmpar=areas;
  while (tmpar!=NULL)
  {
    tmar=((parea)(tmpar->data));

    if ( ((tmar->flags!=NULL) && (poschar(tmar->flags,'P')!=0xFFFF)) &&
         (config.queuepath!=NULL))
    {
      tmpar=tmpar->next;
      continue;
    }

    tmptc=((parea)(tmpar->data))->tics;
    while (tmptc!=NULL)
    {

      ttic=(pticrec)(tmptc->data);
      getticpath(ttic,tst1);

      if ( (ttic->bad==good) && (!checkstrexist(paths,tst1)) )
      {
        write2log(filechar,1,38,tst1);

        strmalcpy(&(tempstring),tst1);

        if (paths==NULL) newcollect(&paths,tempstring);
        else addcollect2end(paths,tempstring);

        strmalcpy(&(tempstring),ttic->filename);
        newcollect(&names,tempstring);

        // Пpосмотpим остальные TIC'и на пpедмет обнаpyжения TIC'ов из той
        // же диpектоpии
        tmpar2=tmpar;
        while (tmpar2!=NULL)
        {
          if (tmpar2==tmpar) tmptc2=tmptc->next;
          else tmptc2=((parea)(tmpar2->data))->tics;

          while (tmptc2!=NULL)
          {
            ttic2=(pticrec)(tmptc2->data);
            getticpath(ttic2,tst2);
            if ((strcmp(tst1,tst2)==0) && (ttic2->bad==good))
            {
              strmalcpy(&(tempstring),ttic2->filename);
              addcollect2end(names,tempstring);
            }
            tmptc2=tmptc2->next;
          }
          tmpar2=tmpar2->next;
        }

        deletedescs(tst1,names);
        clearcollect(names,free);
      }
      tmptc=tmptc->next;
    }
    tmpar=tmpar->next;
  }

  clearcollect(paths,free);
  mychdir(config.inbound);
}

// записывает описания к файлам в FILES.BBS
void writedescs()
{
  dword lpop;
  FILE *fp;
  char tst1[512],
       tst2[512];
  pcollect tmpar,tmpar2,
           tmptc,tmptc2,
           paths;
  pticrec  ttic,ttic2;
  pchar    tempstring;
  parea    tmar;

  paths=NULL;
  tmpar=areas;
  while (tmpar!=NULL)
  {
    tmar=((parea)(tmpar->data));

    if ( ((tmar->flags!=NULL) && (poschar(tmar->flags,'P')!=0xFFFF)) &&
         (config.queuepath!=NULL))
    {
      tmpar=tmpar->next;
      continue;
    }

    tmptc=((parea)(tmpar->data))->tics;
    while (tmptc!=NULL)
    {
      ttic=(pticrec)(tmptc->data);
      getticpath(ttic,tst1);
      if ((ttic->bad==good) && (!checkstrexist(paths,tst1)))
      {
        getticpath(ttic,tst1);
        write2log(filechar,1,39,tst1);
        mychdir(tst1);

        strmalcpy(&(tempstring),tst1);
        if (paths==NULL) newcollect(&paths,tempstring);
        else addcollect2end(paths,tempstring);

        fp=myfopen(config.descfile,"at");
        if (fp!=NULL)
        {
          desc2file(fp,ttic);

          // Пpосмотpим остальные TIC'и на пpедмет обнаpyжения TIC'ов из той
          // же диpектоpии
          tmpar2=tmpar;
          while (tmpar2!=NULL)
          {
            if (tmpar2==tmpar) tmptc2=tmptc->next;
            else tmptc2=((parea)(tmpar2->data))->tics;

            while (tmptc2!=NULL)
            {
              ttic2=(pticrec)(tmptc2->data);
              getticpath(ttic2,tst2);
              if ((strcmp(tst1,tst2)==0) && (ttic2->bad==good))
                desc2file(fp,ttic2);
              tmptc2=tmptc2->next;
            }                                   // while (tmptc2!=NULL)
            tmpar2=tmpar2->next;
          }                                     // while (tmpar2!=NULL)
          myfclose(fp);
        }                                       // if (fp!=NULL)
      }                                         // if (ttic->bad==good) && ...
      tmptc=tmptc->next;
    }                                           // while (tmptc!=NULL)
    tmpar=tmpar->next;
  }                                             // while (tmpar!=NULL)

  clearcollect(paths,free);
  mychdir(config.inbound);
}

// Обновление файла псевдонимов
void updmagic()
{
  dword kl,lk,lm;
  FILE *f1,
       *f2;
  char tst1[512],
       tst2[512],
       tst3[512],
       tst4[256];
  pcollect tmpar,
           tmptc;
  pticrec  ttic;
  parea    tmar;     

  write2log(workchar,1,50);

  getonlydir(config.magicnames,tst1);
  kl=strlen(tst1);
  createdirs(tst1);
  mychdir(tst1);

  tmpar=areas;
  while (tmpar!=NULL)
  {
    tmar=((parea)(tmpar->data));

    if ( ((tmar->flags!=NULL) && (poschar(tmar->flags,'P')!=0xFFFF)) ||
         ((tmar->flags!=NULL) && (poschar(tmar->flags,'M')!=0xFFFF)) )
    {
      tmpar=tmpar->next;
      continue;
    }

    tmptc=((parea)(tmpar->data))->tics;

    while (tmptc!=NULL)
    {
      ttic=(pticrec)(tmptc->data);

      if ((ttic->magic!=NULL) && (ttic->bad==good) &&
          ((getlink(ttic->from)->flags==NULL) ||
           (poschar(getlink(ttic->from)->flags,'M')==0xFFFF)))
      {
        f1=NULL;
        f2=NULL;
        f1=myfopen(config.magicnames+kl,"rt");
        if (f1==NULL)
        {
          f1=myfopen(config.magicnames+kl,"wt");
          if (f1==NULL) return;
          fputs(";\n; Automaticaly created file by DM Tic\n;\n",f1);
          myfclose(f1);
          f1=myfopen(config.magicnames+kl,"rt");
        }

        f2=myfopen("DMMAGIC.$$$","wt");
        if (f2==NULL)
        {
          myfclose(f1);
          return;
        }

        lk=0;

        if (config.magicadd!=NULL)
        {
          strcpy(tst3,config.magicadd);
          strcat(tst3,ttic->magic);
        } else strcpy(tst3,ttic->magic);

        while (fgets(tst1,510,f1)!=NULL)
        {
          lm=poschar(tst1,' ');
          if (lm==0xFFFF || tst1[0]==';')
          {
            fputs(tst1,f2);
            continue;
          }

          strncpy(tst2,tst1,lm);
          tst2[lm]=0;
          upcasestr(tst2);

          if (strcmp(tst2,tst3)==0)
          {
            lk=1;
            padright(tst2,' ',config.magicpos-1);
            strcpy(tst1,tst2);
            getticpath(ttic,tst4);
            strcat(tst1,tst4);
            strcat(tst1,ttic->filename);
            strcat(tst1,"\n");
          }
          fputs(tst1,f2);
        }   

        if (!lk)
        {
          strcpy(tst2,tst3);
          padright(tst2,' ',config.magicpos-1);
          strcpy(tst1,tst2);
          getticpath(ttic,tst4);
          strcat(tst1,tst4);
          strcat(tst1,ttic->filename);
          strcat(tst1,"\n");
          fputs(tst1,f2);
        }

        myfclose(f1);
        myfclose(f2);
        remove(config.magicnames+kl);
        rename("DMMAGIC.$$$",config.magicnames+kl);
      }
      tmptc=tmptc->next; 
    }
    tmpar=tmpar->next;
  }
}

void checkautostart()
{
  dword i;
  char tst1[512],
       tst2[512],
       tst3[50];
  FILE *f1;

  pcollect tmpar,
           tmptc,
           tmpas;
  pticrec  ttic;

  tmpar=areas;
  while (tmpar!=NULL)
  {

    tmpas=autostart;
    while (tmpas!=NULL)
    {
      if ((strcmp(((pautostart)(tmpas->data))->area,
                  ((parea)(tmpar->data))->area)!=0) &&
          (((pautostart)(tmpas->data))->area[0]!='*') )
      {
        tmpas=tmpas->next;
        continue;
      }

      strcpy(tst3,((pautostart)(tmpas->data))->filename);

      tmptc=((parea)(tmpar->data))->tics;

      while (tmptc!=NULL)
      {
        ttic=(pticrec)(tmptc->data);

        if ((ttic->bad==good) &&
            ((wildmat(ttic->filename,tst3)) || wildmat(ttic->magic,tst3)))
        {

          strcpy(tst1,((pautostart)(tmpas->data))->cmd);
          filltempl("@FILE",ttic->filename,tst1);
          getticpath(ttic,tst2);
          i=strlen(tst2);
          tst2[i-1]=0;
          filltempl("@PATH",tst2,tst1);
          tst2[i-1]='/';
          tst2[i]=0;
          write2log(workchar,2,61,tst1);
          #ifdef __DOS__
          __djgpp_exception_toggle();
          #endif
          system(tst1);
          #ifdef __DOS__
          __djgpp_exception_toggle();
          #endif
          mychdir(tst2);
          ttic->crc=getcrc(ttic->filename);
          f1=fopen(ttic->filename,"rb");
          ttic->filesize=filelength(fileno(f1));
          myfclose(f1);
        }

        tmptc=tmptc->next;
      }

      tmpas=tmpas->next;
    }

    tmpar=tmpar->next;
  }
}

void checkautoflags()
{
  FILE *f1;

  pcollect tmpar,
           tmptc,
           tmpaf;
  pticrec  ttic;
  char     tst3[50];

  tmpar=areas;
  while (tmpar!=NULL)
  {

    tmpaf=autoflags;
    while (tmpaf!=NULL)
    {
      if ((strcmp(((pautoflag)(tmpaf->data))->area,
                  ((parea)(tmpar->data))->area)!=0) &&
          (((pautoflag)(tmpaf->data))->area[0]!='*') )
      {
        tmpaf=tmpaf->next;
        continue;
      }

      strcpy(tst3,((pautoflag)(tmpaf->data))->mask);

      tmptc=((parea)(tmpar->data))->tics;

      while (tmptc!=NULL)
      {
        ttic=(pticrec)(tmptc->data);

        if ((ttic->bad==good) &&
            ((wildmat(ttic->filename,tst3)) || wildmat(ttic->magic,tst3)))
        {

          f1=fopen(((pautoflag)(tmpaf->data))->flag,"at");
          if (f1!=NULL) fclose(f1);
        }

        tmptc=tmptc->next;
      }

      tmpaf=tmpaf->next;
    }

    tmpar=tmpar->next;
  }
}

void cutdescs(pticrec ttic)
{
  pcollect cr;
  pcollect t1;
  char     tst1[512],
           tst2[512];
  pchar    tempstring;
  dword    cutmarg;

  cr=NULL;
  t1=ttic->desc;
  if (ttic->newdesc!=NULL) t1=ttic->newdesc;
  if (t1==NULL) return;

  debug2log('D',"Cutting description for %s",ttic->filename);

  while (t1!=NULL)
  {
    strcpy(tst1,(pchar)(t1->data));
    while (strlen(tst1)>(config.desccut))
    {
      strcpy(tst2,tst1);
      cutmarg=config.desccut;
      while (cutmarg) if (tst1[cutmarg--]==32) {cutmarg++;break;};
      if ((config.desccut-cutmarg)>10) cutmarg=config.desccut;
      tst2[cutmarg]=0;
      if (tst1[cutmarg]==32) cutmarg++;
      deletestr(tst1,1,cutmarg);
      strmalcpy(&(tempstring),tst2);
      if (cr==NULL) newcollect(&cr,tempstring);
      else addcollect2end(cr,tempstring);
    }
    strmalcpy(&(tempstring),tst1);
    if (cr==NULL) newcollect(&cr,tempstring);
    else addcollect2end(cr,tempstring);

    t1=t1->next;
  }

  if (ttic->newdesc!=NULL) clearcollect(ttic->newdesc,free);
  ttic->newdesc=cr;
}

void checkdupes()
{
  char tst1[512];
  pcollect tmpar,
           tmpac,
           tmpsk,
           tmptc;
  pticrec  ttic;
  pskipdupe skdp;
  dword    flg;


  tmpar=areas;
  while (tmpar!=NULL)
  {
    tmptc=((parea)(tmpar->data))->tics;
    while (tmptc!=NULL)
    {
      ttic=(pticrec)(tmptc->data);

      tmpsk=skipdupe;
      flg=0;
      while (tmpsk!=NULL)
      {
        skdp=(pskipdupe)(tmpsk->data);

        if ( (wildmat(ttic->filename,skdp->mask)) &&
             (
               (strcmp(ttic->area,skdp->area)==0) ||
               (strcmp(skdp->area,"*")==0)
             )
           )
        {
          tmptc=tmptc->next;
          flg=1;
          break;
        }

        tmpsk=tmpsk->next;
      }

      if (flg) continue;

      getticpath(ttic,tst1);
      createdirs(tst1);
      mychdir(tst1);

      if ((checkfile(ttic->filename)) && (getcrc(ttic->filename)==ttic->crc))
      {
        mychdir(config.inbound);
        write2log(workchar,1,75,ttic->filename,ttic->area);
        ttic->bad=bads;
        if (!copyfile(ttic->filename,config.dupepath)) remove(ttic->filename);
        if (!copyfile(ttic->ticname,config.dupepath)) remove(ttic->ticname);
      }

      if (config.checkall)
      {
        tmpac=areas;
        while (tmpac!=NULL)
        {
          strcpy(tst1,((parea)(tmpac->data))->path);
          strcat(tst1,ttic->filename);
          if ((checkfile(tst1)) && (getcrc(tst1)==ttic->crc))
          {
            mychdir(config.inbound);
            write2log(workchar,1,75,ttic->filename,ttic->area);
            ttic->bad=bads;
            if (!copyfile(ttic->filename,config.dupepath)) remove(ttic->filename);
            if (!copyfile(ttic->ticname,config.dupepath)) remove(ttic->ticname);
          }

          tmpac=tmpac->next;
        }

        tmpac=autocopy;
        while (tmpac!=NULL)
        {
          strcpy(tst1,((pautocopy)(tmpac->data))->path);
          strcat(tst1,ttic->filename);
          if ((checkfile(tst1)) && (getcrc(tst1)==ttic->crc))
          {
            mychdir(config.inbound);
            write2log(workchar,1,75,ttic->filename,ttic->area);
            ttic->bad=bads;
            if (!copyfile(ttic->filename,config.dupepath)) remove(ttic->filename);
            if (!copyfile(ttic->ticname,config.dupepath)) remove(ttic->ticname);
          }
          tmpac=tmpac->next;
        }
      } /*if config.checkall */

      tmptc=tmptc->next;
    }                                                   // while (tmptc!=NULL)

    tmpar=tmpar->next;
  }                                                     // while (tmpar!=NULL)
  mychdir(config.inbound);
}

void createbinkpath(taddr lnk,pchar tst1)
{
  char tst2[50];

  strcpy(tst1,config.outbound);

  debug2log('D',"Building a BINKley-style filename");

  if (lnk.zone!=((paddr)((config.address)->data))->zone)
  {
    strcat(tst1,".");
    whl(lnk.zone,tst2,16);
    padleft(tst2,'0',3);
    strcat(tst1,tst2);
  }
  strcat(tst1,"/");
  createdirs(tst1);

  whl(lnk.net,tst2,16);
  padleft(tst2,'0',4);
  strcat(tst1,tst2);

  whl(lnk.node,tst2,16);
  padleft(tst2,'0',4);
  strcat(tst1,tst2);

  if (lnk.point!=0)
  {
    strcat(tst1,".PNT/");
    createdirs(tst1);

    whl(lnk.point,tst2,16);
    padleft(tst2,'0',8);
    strcat(tst1,tst2);
  }
}

// Посылает отложенные аттачи
void senddelayedattach()
{
  FILE *fp,
       *f2;
  char tst1[512],
       tst2[512],
       tst3[512];
  taddr addr;
  plink lnk;

  pcollect tmplnk;

  mychdir(selfpath);
  fp=fopen("DELAYED.ATT","rt");
  if (fp==NULL) return;

  write2log(workchar,1,84);

  while (fgets(tst1,510,fp)!=NULL)
  {
    str2addr(tst1,&addr);
    lnk=getlink(addr);
    if (lnk!=NULL) lnk->hasdelayed=1;
  }
  myfclose(fp);
  remove("DELAYED.ATT");

  tmplnk=links;
  while (tmplnk!=NULL)
  {
    lnk=(plink)(tmplnk->data);

    if (lnk->hasdelayed)
    {
      createbinkpath(lnk->link,tst1);
      strcpy(tst2,tst1);
      strcat(tst2,".DMT");

      if (lnk->hold) strcat(tst1,".HLO");
      else strcat(tst1,".DLO");

      fp=fopen(tst1,"at");
      if (fp==NULL) continue;

      f2=fopen(tst2,"rt");
      if (f2==NULL)
      {
        myfclose(fp);
        lnk->hasdelayed=0;
        continue;
      }

      while (fgets(tst3,510,f2)!=NULL) fputs(tst3,fp);
      myfclose(f2);
      myfclose(fp);
      lnk->hasdelayed=0;
      remove(tst2);
    }

    tmplnk=tmplnk->next;
  }
}

void writedelayedattach()
{
  FILE *fp;
  dword lk;
  char tst1[128];

  pcollect tmplnk;

  lk=1;
  mychdir(selfpath);
  tmplnk=links;
  while (tmplnk!=NULL)
  {
     if (((plink)(tmplnk->data))->hasdelayed)
     {
       lk=0;
       break;
     }
     tmplnk=tmplnk->next;
  }

  if (lk) return;

  write2log(workchar,1,85);

  fp=fopen("DELAYED.ATT","wt");

  tmplnk=links;
  while (tmplnk!=NULL)
  {
     if (((plink)(tmplnk->data))->hasdelayed)
     {
       addr2str(((plink)(tmplnk->data))->link,tst1);
       fputs(tst1,fp);
       fputc('\n',fp);
     }
     tmplnk=tmplnk->next;
  }
  myfclose(fp);
}

void tossfiles()
{
  pcollect tmpar,tmptc;

  senddelayedattach();

  mychdir(config.inbound);

  readtics();

  if (config.dupepath!=NULL) checkdupes();

  if (config.extractdiz) extractdizes();

  if (config.adddiz) adddizes();

  if (config.desccut)
  {
    tmpar=areas;
    while (tmpar!=NULL)
    {
      tmptc=((parea)(tmpar->data))->tics;
      while (tmptc!=NULL)
      {
        if (((pticrec)(tmptc->data))->bad==good)
          cutdescs((pticrec)(tmptc->data));
        tmptc=tmptc->next;
      }
      tmpar=tmpar->next;
    }
  }

  if (processfiles())
  {
    write2log(errchar,1,70);
    endwork(1);
  }

  if (config.updfilesbbs)
  {
    if (config.deleteold) deleteolddescs();
    writedescs();
  }

  if (config.annticpath==NULL)
  {
    tmpar=announce;
    while (tmpar!=NULL)
    {
      announcefiles((pannounce)(tmpar->data));
      tmpar=tmpar->next;
    }
    if (config.annfile!=NULL) announce2file();
  }
  else writeanntics();

  if (config.magicnames!=NULL) updmagic();

  if (autostart!=NULL) checkautostart();

  if (autoflags!=NULL) checkautoflags();

  mychdir(config.inbound);

  removealltics(1);

  mychdir(selfpath);
}

#endif