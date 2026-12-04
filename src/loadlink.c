
// Загpyзка файла линков
void loadlinks()
{
  FILE *linkfile;
  char tst1[512],
       tst2[512];
  dword k,
        z;
  plink link;

  write2log(workchar,1,7);

  linkfile=myfopen("DMTLINKS.INI","rt");
  if (linkfile==NULL) return;

  while (fgets(tst1,510,linkfile)!=NULL)
  {
    if (strlen(tst1)<5) continue;

    tab2spc(tst1);
    delfirstspace(tst1);
    k=poschar(tst1,' ');
    if ((tst1[0]==';') || (k==0xFFFF)) continue;

    z=strlen(tst1)-1;
    if (z>510) continue; // если вдpyг баг какой...

    if (tst1[z]=='\n') tst1[z]=0;
    upcasestr(tst1);
    strncpy(tst2,tst1,k);
    tst2[k]=0;
    if (strcmp(tst2,"LINK")==0)
    {

      link=newlink(link);

      doblackwork(tst1,tst2,&k);
      if (k==0xFFFF)
      {
        freelink(link);
        continue;
      }
      str2addr(tst2,&(link->link));

      doblackwork(tst1,tst2,&k);
      if (k==0xFFFF)
      {
        freelink(link);
        continue;
      }
      strmalcpy(&(link->group),tst2);

      doblackwork(tst1,tst2,&k);
      if (k==0xFFFF)
      {
        freelink(link);
        continue;
      }
      strmalcpy(&(link->password),tst2);

      doblackwork(tst1,tst2,&k);
      if (k==0xFFFF)
      {
        freelink(link);
        continue;
      }
      link->security=atol(tst2);

      doblackwork(tst1,tst2,&k);
      if (k==0xFFFF)
      {
        freelink(link);
        continue;
      }
      if (strcmp(tst2,"YES")==0) link->autocreate=1;
      else  link->autocreate=0;

      doblackwork(tst1,tst2,&k);
      if (k==0xFFFF)
      {
        freelink(link);
        continue;
      }
      if (strcmp(tst2,"YES")==0) link->hold=1;
      else  link->hold=0;

      doblackwork(tst1,tst2,&k);
      if (k==0xFFFF)
      {
        freelink(link);
        continue;
      }
      str2addr(tst2,&(link->useaka));

      doblackwork(tst1,tst2,&k);
      if (tst2[0]=='A') link->active=1;
      else link->active=0;
      if (k!=0xFFFF)
      {
        doblackwork(tst1,tst2,&k);
        strmalcpy(&(link->flags),tst2);
      }

      if (links==NULL) newcollect(&links,link);
      else addcollect2end(links,link);
    }
  }

  myfclose(linkfile);
}

void loadareas()
{
  FILE *areafile;
  char tst1[512],
       tst2[512];
  dword k,
        z;
  parea area;


  mychdir(selfpath);

  areafile=myfopen("DMTAREAS.INI","rt");
  if (areafile==NULL) return;
  area=NULL;

  write2log(workchar,1,8);

  while (fgets(tst1,510,areafile)!=NULL)
  {
    if (strlen(tst1)<5) continue;

    tab2spc(tst1);
    delfirstspace(tst1);
    k=poschar(tst1,' ');

    if ((tst1[0]==';') || (k==0xFFFF)|| (k==0)) continue;
    z=strlen(tst1)-1;
    if (tst1[z]=='\n') tst1[z]=0;
    strncpy(tst2,tst1,k);
    tst2[k]=0;
    upcasestr(tst2);

    if (strcmp(tst2,"AREA")==0)
    {
      area=newarea(area);

      doblackwork(tst1,tst2,&k);
      if (k==0xFFFF)
      {
        freearea(area);
        area=NULL;
        continue;
      }
      upcasestr(tst2);
      strmalcpy(&(area->area),tst2);

      doblackwork(tst1,tst2,&k);
      if (k==0xFFFF)
      {
        freearea(area);
        area=NULL;
        continue;
      }
      makenpath(tst2);
      strmalcpy(&(area->path),tst2);
      anchorpath(&area->path);

      doblackwork(tst1,tst2,&k);
      if (k==0xFFFF)
      {
        freearea(area);
        area=NULL;
        continue;
      }
      upcasestr(tst2);
      strmalcpy(&(area->group),tst2);

      doblackwork(tst1,tst2,&k);
      if (k==0xFFFF)
      {
        freearea(area);
        area=NULL;
        continue;
      }
      area->readsec=atol(tst2);

      doblackwork(tst1,tst2,&k);
      if (k==0xFFFF)
      {
        freearea(area);
        area=NULL;
        continue;
      }
      area->writesec=atol(tst2);

      doblackwork(tst1,tst2,&k);
      str2addr(tst2,&(area->useaka));

      if (k!=0xFFFF)
      {
        doblackwork(tst1,tst2,&k);
        upcasestr(tst2);
        strmalcpy(&(area->flags),tst2);
        if (poschar(tst2,'P')!=0xFFFF) config.havepass=1;
      }

      if (areas==NULL) newcollect(&areas,area);
      else addcollect2end(areas,area);
    }

    if ((strcmp(tst2,"DESC")==0) && (area!=NULL))
    {
      doblackwork(tst1,tst2,&k);
      strmalcpy(&(area->desc),tst1);
    }

    if ((strcmp(tst2,"LINKS")==0) && (area!=NULL))
    while (k!=0xFFFF)
    {
      dword status=0;
      plinkdesc lnkdesc;
      plink lnk;
      taddr tempaddr;

      doblackwork(tst1,tst2,&k);
      if (tst2[0]=='!')
      {
        status=1;
        deletestr(tst2,1,1);
      }
      if (tst2[0]=='~')
      {
        status=2;
        deletestr(tst2,1,1);
      }
      str2addr(tst2,&tempaddr);
      lnk=getlink(tempaddr);
      if (lnk==NULL) continue;

      if (status==0)
      {
        if ((lnk->security >= area->readsec) &&
           (lnk->security < area->writesec)) status=1;
        if ((lnk->security >= area->writesec) &&
           (lnk->security < area->readsec)) status=2;
      }

      lnkdesc=malloc(sizeof(linkdesc));
      lnkdesc->link=lnk;
      lnkdesc->status=status;
      if (area->links==NULL) newcollect(&(area->links),lnkdesc);
      else addcollect2end(area->links,lnkdesc);
    }
  }

  myfclose(areafile);
}
