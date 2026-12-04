#ifndef DELLPASS_INCLUDED
#define DELLPASS_INCLUDED

// Удаление отсyтствyющих файлов из Passthrough файлэх
void deletepass()
{
  struct find_t dirinfo;
  pticrec ttic;
  dword rc,
        checkread;
  pcollect nams;
  pcollect tempareas;
  parea area;
  pchar tempstring;

  debug2log('I',"Checking for passthrough fileechoes presence");

  if (!config.havepass) return;

  write2log(ticchar,1,23);

  debug2log('I',"Changing directory to %s",config.outtics);
  mychdir(config.outtics);

  #ifndef _MSC_VER
  rc=_dos_findfirst("*.TIC",_A_NORMAL,&dirinfo);
  #else
  rc=_findfirst("*.TIC",&dirinfo);
  #endif
  while (!rc)
  {
    debug2log('I',"Found file %s",dirinfo.name);
    ttic=malloc(sizeof(struct ticrec));
    checkread=readtic(dirinfo.name,ttic);
    if (checkread==0xFF2)
    {
      write2log(errchar,0,86);
      #ifndef _MSC_VER
      _dos_findclose(&dirinfo);
      #endif
      freetic(ttic);
      return;
    }
    if (checkread!=0)
    {
      freetic(ttic);
      #ifdef _MSC_VER
      rc=_findnext(rc,&dirinfo);
      #else
      rc=_dos_findnext(&dirinfo);
      #endif
      continue;
    }

    debug2log('I',"TIC is for file %s",ttic->filename);
    debug2log('I',"TIC loaded succesfully. Looking for an area");

    area=getarea(ttic->area);
    if ((area==NULL) || (area->flags==NULL) || (poschar(area->flags,'P')==0xFFFF))
    {
      freetic(ttic);
      #ifdef _MSC_VER
      rc=_findnext(rc,&dirinfo);
      #else
      rc=_dos_findnext(&dirinfo);
      #endif
      continue;
    }

    debug2log('I',"Area founded");

    if (area->tics==NULL) newcollect(&(area->tics),ttic);
    else addcollect2end(area->tics,ttic);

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

  tempareas=areas;
  while (tempareas!=NULL)
  {
    area=(parea)(tempareas->data);
    nams=NULL;

    if ((area->flags!=NULL) && (poschar(area->flags,'P')!=0xFFFF))
    {
      write2log(workchar,1,64,area->area);
      debug2log('I',"Changing to directory %s",area->path);
      mychdir(area->path);

      #ifndef _MSC_VER
      rc=_dos_findfirst("*.*",_A_NORMAL+_A_ARCH+_A_RDONLY,&dirinfo);
      #else
      rc=_findfirst("*.*",&dirinfo);
      #endif
      while (!rc)
      {
        debug2log('I',"Founded file %s",dirinfo.name);
        if ((stricmp(dirinfo.name,config.descfile)==0) ||
            (dirinfo.attrib==_A_SUBDIR))
        {
          #ifdef _MSC_VER
          rc=_findnext(rc,&dirinfo);
          #else
          rc=_dos_findnext(&dirinfo);
          #endif
          continue;
        }

        debug2log('I',"Checking for file presence in TICs data");
        ttic=checkticfile(area->tics,dirinfo.name);

        if (ttic==NULL)
        {
          write2log(workchar,2,65,dirinfo.name);

          strmalcpy(&tempstring,dirinfo.name);

          if (nams==NULL) newcollect(&nams,tempstring);
          else addcollect2end(nams,tempstring);

          _dos_setfileattr(dirinfo.name,_A_NORMAL);

          remove(dirinfo.name);
        }

        #ifdef _MSC_VER
        rc=_findnext(rc,&dirinfo);
        #else
        rc=_dos_findnext(&dirinfo);
        #endif
      } /* while */
      #ifdef _MSC_VER
      _findclose(rc);
      #else
      #if defined(__OS2__) || defined(__NT__) || defined(DMTIC_POSIX)
      _dos_findclose(&dirinfo);
      #endif
      #endif

      if ((config.updfilesbbs) && (nams!=NULL)) deletedescs(area->path,nams);

      clearcollect(nams,free);
    }  /* if */

    tempareas=tempareas->next;
  }
}

#endif