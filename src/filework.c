#ifndef FILEWORK_INCLUDED
#define FILEWORK_INCLUDED

struct tbuf {
           FILE *f;
           pchar buf;
            };

#define maxbuf 100

struct tbuf fbuffers[maxbuf];

// Откpыть файл с одновpеменным созданием для него бyфеpа
// в слyчае необходимости
FILE *myfopen(pchar fname,pchar mode)
{
  FILE *fp;
  dword lp;

  debug2log('B',"Gonna open file %s",fname);
  fp=fopen(fname,mode);
  if (fp==NULL)
  {
     write2log(errchar,3,0,fname,strerror(errno));
     return(NULL);
  }

  debug2log('B',"Setting buffer");
  if (config.bufsize)
  {
    for (lp=0;lp<maxbuf;lp++)
    if (fbuffers[lp].f==NULL)
    {
      fbuffers[lp].f=fp;
      fbuffers[lp].buf=malloc(config.bufsize);
      setvbuf(fp,fbuffers[lp].buf,_IOFBF,config.bufsize);
      break;
    }
  }
  return(fp);
}

// Закpыть файла с освобождением бyфеpа, выделенного для него,
// если таковой сyществyет
void myfclose(FILE *fp)
{
  dword lp;

  debug2log('B',"Gonna close some file");
  for (lp=0;lp<maxbuf;lp++)
  if (fbuffers[lp].f==fp)
  {
    fbuffers[lp].f=NULL;
    fclose(fp);
    if (config.bufsize) free(fbuffers[lp].buf);
    return;
  }

  fclose(fp);
}

// Скопиpовать файл source в диpектоpию destin
// 0 - в слyчае yдачи, errno - в слyчае ошибки, 0xFF2 - нехватка памяти
int copyfile(pchar source,pchar destin)
{
  char dest[PATH_MAX];
  struct stat st, existing;
  int result = 0;
  unsigned char buffer[32768];
  size_t count;

  write2log(filechar,4,5,source,destin);
  int n = snprintf(dest, sizeof dest, "%s%s", destin, source + getonlyfile(source));
  if (n < 0 || (size_t)n >= sizeof dest) return ENAMETOOLONG;

  FILE *src = myfopen(source,"rb");
  if (!src) return errno;
  if (fstat(fileno(src), &st) == -1)
  {
    result = errno;
    myfclose(src);
    return result;
  }
  if (stat(dest, &existing) == 0 && st.st_dev == existing.st_dev && st.st_ino == existing.st_ino)
  {
    myfclose(src);
    return EINVAL;
  }
  FILE *dst = fopen(dest,"wb");
  if (!dst)
  {
    result = errno;
    myfclose(src);
    return result;
  }
  while ((count = fread(buffer, 1, sizeof buffer, src)) != 0)
    if (fwrite(buffer, 1, count, dst) != count) { result = EIO; break; }
  if (ferror(src) || fflush(dst) != 0) result = EIO;
  if (!result)
  {
#if defined(__APPLE__) && defined(_POSIX_C_SOURCE) && !defined(_DARWIN_C_SOURCE)
    struct timespec times[] = {{st.st_atime, st.st_atimensec}, {st.st_mtime, st.st_mtimensec}};
#elif defined(__APPLE__)
    struct timespec times[] = {st.st_atimespec, st.st_mtimespec};
#else
    struct timespec times[] = {st.st_atim, st.st_mtim};
#endif
    (void)futimens(fileno(dst), times);
  }
  if (fclose(dst) != 0) result = EIO;
  myfclose(src);
  return result;
}

// Записать описания в файл
void desc2file(FILE *fp,pticrec ttic)
{
  pchar fillstr=NULL;
  pcollect cr;
  char tst1[512],tst2[128];

  write2log(filechar,2,40,ttic->filename);

  if (config.longpos)
  {
    fillstr=malloc(config.longpos-1);
    memset(fillstr,32,config.longpos-1);
    fillstr[config.longpos-1]=0;
  }

  debug2log('B',"Filling descline");
  strcpy(tst1,config.descline);
  whl(ttic->filesize,tst2,10);
  filltempl2("@S",tst2,tst1);
  filltempl2("@N",ttic->filename,tst1);

  cr=ttic->desc;
  if (ttic->newdesc!=NULL) cr=ttic->newdesc;
  if (cr==NULL)
  {
    filltempl2("@D","No description found",tst1);
    fputs(tst1,fp);
    fputc('\n',fp);
    return;
  }

  filltempl2("@D",(pchar)(cr->data),tst1);
  fputs(tst1,fp);
  fputc('\n',fp);

  while (cr->next!=NULL)
  {
    cr=cr->next;
    if (config.longpos) fputs(fillstr,fp);
    if (config.longsymb) fputc(config.longsymb,fp);
    fputs((pchar)(cr->data),fp);
    fputc('\n',fp);
  }

  if (config.longpos) free(fillstr);
}

// Удалить описания к файлам, имена котоpых в names, из files.bbs
// диpектоpии path
// 0 - yдачно, errno - нет
int deletedescs(pchar path,pcollect names)
{
  FILE *f1,
       *f2;
  char tst1[512],
       tst2[512];
  dword lpop,
        comm,
        kill;

  debug2log('B',"Gonna to remove some trash from %s",config.descfile);
  mychdir(path);

  f1=myfopen(config.descfile,"rt");
  if (f1==NULL) return(errno);

  f2=myfopen("FILES.TMP","wt");
  if (f2==NULL)
  {
     myfclose(f1);
     return(errno);
  }

  kill=0;

  while (fgets(tst1,510,f1)!=NULL)
  {
    tab2spc(tst1);

    debug2log('B',"Analyzing: %s",tst1);

    strcpy(tst2,tst1);
    delfirstspace(tst2);

    comm=0;

    if (config.longpos)
    {
      comm=1;
      for (lpop=0;lpop<(config.longpos-1);lpop++) if (tst1[lpop]!=32) comm=0;
    }

    if ((config.longsymb) && (tst2[0]==config.longsymb)) comm=1;
    if ((config.dlctype!=NULL) && (tst1[config.dlcpos]==config.dlctype[0])) comm=0;

    if (comm) debug2log('B',"Fuck! It's just a comment!");
    else debug2log('B',"Look at this :-[ ]! The first description line!");

    if ((comm) && (!kill))
    {
      fputs(tst1,f2);
      continue;
    }

    if (!comm)
    {
      lpop=poschar(tst1,' ');
      if (lpop==0xFFFF)
      {
        fputs(tst1,f2);
        continue;
      }
      strncpy(tst2,tst1,lpop);
      tst2[lpop]=0;
      kill=checkstrexist(names,tst2);
      if (!kill) fputs(tst1,f2);
    }
  }

  myfclose(f1);
  myfclose(f2);

  remove(config.descfile);
  rename("FILES.TMP",config.descfile);
  return(0);
}

void sendmessage(pchar from,pchar to_,pchar subj,plink lnk,pchar txtfile,dword attribs)
{
  char tst1[256],
       tst2[256],
       tst3[256];
  msgrec mr;
  dword  errcheck;

  debug2log('B',"Someone wants to send a message to %s",to_);
  debug2log('B',"The topic is %s",subj);

  tst3[0]=0;

  strcpy(tst1,"--- DM Tic ");
  strcat(tst1,vernum);
  strcat(tst1,"-");
  strcat(tst1,osver);

  strcpy(tst2,config.origin);

  mr.origaddress=lnk->useaka;
  mr.destaddress=lnk->link;

  strmalcpy(&(mr.from),from);
  strmalcpy(&(mr.to_),to_);
  strmalcpy(&(mr.subj),subj);

  mr.flagstring=NULL;
  if ((lnk->flags!=NULL) && (poschar(lnk->flags,'D')!=0xFFFF)) strmalcpy(&(mr.flagstring),"DIR");

  mr.tearline=tst1;
  mr.origin=tst2;

  strmalcpy(&(mr.pid),tst1+4);
  mr.attribute=attribs;
  if ((lnk->flags!=NULL) && (poschar(lnk->flags,'C')!=0xFFFF)) mr.attribute+=_CRA;
  if (lnk->hold) mr.attribute+=_HLD;

  nextmsgname(config.outmail,tst3);
  insertstr(tst3,config.outmail,1);
  errcheck=createmessage(mr,1,txtfile,tst3);

  addr2str(mr.destaddress,tst3);
  if (errcheck) write2log(errchar,1,89,tst3,strerror(errno));

  free(mr.from);
  free(mr.to_);
  free(mr.pid);
  free(mr.subj);
  free(mr.flagstring);
}

char *myfgets(char *buf,FILE *fp)
{
  char t;
  unsigned int lpop=0,noerr;

  while (noerr=fread(&t,1,1,fp),noerr && ((t==13) || (t==10) || (t==0)));

  if (noerr)
  {
    buf[lpop++]=t;
    while (noerr=fread(&t,1,1,fp),noerr && !((t==13) || (t==10) || (t==0)) && (lpop<510)) buf[lpop++]=t;
  };

  buf[lpop]=0;

  if (buf[0]==0 && !noerr) return(NULL);
  else return(buf);
}
#endif