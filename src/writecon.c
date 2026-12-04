#ifndef WRITECON_INCLUDED
#define WRITECON_INCLUDED

// Запись одной области
void writearea(FILE *f,parea area)
{
  char tst[128];
  dword lnkcnt;
  pcollect lnks;

  debug2log('H',"Writing info on area %s",area->area);

  addr2str(area->useaka,tst);

  fprintf(f,"Area       %s %s %s %d %d %s",
            area->area,
            area->path,
            area->group,
            area->readsec,
            area->writesec,
            tst);

  if (area->flags!=NULL)
  {
    fputc(' ',f);
    fputs(area->flags,f);
  }
  fputc('\n',f);

  if (area->desc!=NULL) fprintf(f,"Desc       %s\n",area->desc);
  if (area->links!=NULL)
  {
    fputs("Links      ",f);
    lnkcnt=0;
    lnks=area->links;

    while (lnks!=NULL)
    {
      if ((lnkcnt%6==0) && (lnkcnt!=0))
      {
        fputc('\n',f);
        fputs("Links      ",f);
      }

      if (((plinkdesc)(lnks->data))->status==1) fputc('!',f);
      if (((plinkdesc)(lnks->data))->status==2) fputc('~',f);
      addr2str(((plinkdesc)(lnks->data))->link->link,tst);
      fprintf(f,"%s ",tst);

      lnkcnt++;
      lnks=lnks->next;
    }
  }
  fputc('\n',f);
}

// Запись одного линка
void writelink(FILE *f,plink link)
{
  char tst[128];

  addr2str(link->link,tst);

  debug2log('H',"Writing link %s",tst);

  fprintf(f,"Link %15s %5s %12s %8d ",
              tst,
              link->group,
              link->password,
              link->security);

  if (link->autocreate) fputs("Yes ",f);
  else fputs("No  ",f);

  if (link->hold) fputs("Yes ",f);
  else fputs("No  ",f);

  addr2str(link->useaka,tst);

  fprintf(f,"%15s ",tst);

  if (link->active) fputc ('A',f);
  else fputc('P',f);

  if (link->flags!=NULL)
  {
    fputc(' ',f);
    fputs(link->flags,f);
  }

  fputc('\n',f);
}

// Запись файла областей
// 0 - yдачно, errno - нет
int writeareas()
{
  FILE *f1,*f2;
  char tst1[512];
  dword k;
  pcollect currecord;

  mychdir(selfpath);

  f1=myfopen("DMTAREAS.INI","rt");
  if (f1==NULL) return(errno);

  f2=myfopen("AREATEMP.INI","wt");
  if (f2==NULL)
  {
    myfclose(f1);
    return(errno);
  }

  currecord=areas;

  while (fgets(tst1,510,f1)!=NULL)
  {
    tab2spc(tst1);

    if (tst1[0]==';')
    {
      fputs(tst1,f2);
      continue;
    }

    k=poschar(tst1,' ');
    if (k==0xFFFF) continue;

    tst1[k]=0;

    if ((stricmp(tst1,"AREA")==0) && (currecord!=NULL))
    {
      writearea(f2,(parea)(currecord->data));
      currecord=currecord->next;
    }
  }

  while (currecord!=NULL)
  {
    fputs(";\n",f2);
    writearea(f2,(parea)(currecord->data));
    currecord=currecord->next;
  }

  myfclose(f1);
  myfclose(f2);

  remove("DMTAREAS.INI");
  rename("AREATEMP.INI","DMTAREAS.INI");

  return(0);
}

// Запись файла линков
// 0 - yдачно, errno - нет
int writelinks()
{
  FILE *f1,*f2;
  char tst[512];
  dword k;
  pcollect currecord;

  mychdir(selfpath);

  f1=myfopen("DMTLINKS.INI","rt");
  if (f1==NULL) return(errno);

  f2=myfopen("LINKTEMP.INI","wt");
  if (f2==NULL)
  {
    myfclose(f1);
    return(errno);
  }

  currecord=links;

  while (fgets(tst,510,f1)!=NULL)
  {
    tab2spc(tst);

    if (tst[0]==';')
    {
      fputs(tst,f2);
      continue;
    }

    k=poschar(tst,' ');
    if (k==0xFFFF) continue;

    tst[k]=0;

    if ((stricmp(tst,"LINK")==0) && (currecord!=NULL))
    {
      writelink(f2,(plink)(currecord->data));
      currecord=currecord->next;
    }
  }

  myfclose(f1);
  myfclose(f2);

  remove("DMTLINKS.INI");
  rename("LINKTEMP.INI","DMTLINKS.INI");

  return(0);
}

#endif