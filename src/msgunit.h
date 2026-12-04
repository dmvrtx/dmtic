/*****************************************************************************
 *                                                                           *
 * Модyль pаботы с .MSG и .PKT файлами                                       *
 *                                                                           *
 *****************************************************************************/

#ifndef MSGUNIT_INCLUDED
#define MSGUNIT_INCLUDED

#include "types.h"

#include      "strs.h"
#include     <stdio.h>
#include      <time.h>

#ifdef __GNUC__
#include   <errno.h>
#endif

#include    <stdlib.h>
#include    <string.h>

#include    "asms.c"

#include    "collect.h"

#define maxmsgtextsize 8001

// Массив названий месяцев
char const *months_[]={"Jan",
                       "Feb",
                       "Mar",
                       "Apr",
                       "May",
                       "Jun",
                       "Jul",
                       "Aug",
                       "Sep",
                       "Oct",
                       "Nov",
                       "Dec"};

// Атpибyты письма
#define _PVT 0x01        // Private
#define _CRA 0x02        // Crash
#define _RCV 0x04        // Received
#define _SNT 0x08        // Sent
#define _ATT 0x10        // Attach
#define _TFS 0x20        // Transit
#define _ORP 0x40        // Orphan
#define _KS  0x80        // Kill after Sent
#define _LOC 0x100       // Local
#define _HLD 0x200       // Hold
#define _FRQ 0x800       // Freq

unsigned long const flagnumber=2;

// возможные флаги письма
char const *flags[]={"DIR",
                     "IMM"};

typedef char datearray[20];

// Заголовок письма
typedef struct {
                 char from[36];
                 char dest[36];
                 char subj[72];
                 datearray date;
                 word timesread,
                      destnode,
                      orignode,
                      cost,
                      orignet,
                      destnet,
                      destzone,
                      origzone,
                      destpoint,
                      origpoint,
                      reply,
                      attribute,
                      seealso;
               } theader;

typedef struct {
                 taddr origaddress, destaddress;
                 pchar from,
                       to_,
                       subj,
                       flagstring,
                       tearline,
                       origin,
                       pid;
                 word attribute;
               } msgrec;

typedef struct {
                 taddr origaddr,destaddr;
                 char from[36];
                 char dest[36];
                 char subj[72];

                 pcollect msgtext;
               } msgread;  

typedef char msgtextbuf[maxmsgtextsize];

pchar tempstring;

// ************** Блок pаботы с типом taddr *****************************

// Обнyление 

void initaddr(taddr *addr)
{
  memset(addr,0,sizeof(taddr));
}

// Пеpевод адpеса в стpокy
void addr2str(taddr addr,char *buf)
{
  char t1[20];

  whl(addr.zone,t1,10);
  strcpy(buf,t1);
  strcat(buf,":");
  whl(addr.net,t1,10);
  strcat(buf,t1);
  strcat(buf,"/");
  whl(addr.node,t1,10);
  strcat(buf,t1);

  if (addr.point!=0)
  {
    strcat(buf,".");
    whl(addr.point,t1,10);
    strcat(buf,t1);
  }
}

int getzone(char *addrstring)
{
  char s[512];
  dword w,k;
  s[0]=0;
  w=0;
  k=poschar(addrstring,':');
  if (k==0xFFFF || k>511) return(0);
  strncpy(s,addrstring,k);
  s[k]=0;
  w=atoi(s);
  return(w);
}

int getnet(char *addrstring)
{
  char s[512];
  dword w,i,j;
  w=0;
  i=poschar(addrstring,':');
  j=poschar(addrstring,'/');
  if ((i==0xFFFF) || (j==0xFFFF) || (i>511) || (j>511) ) return(0);
  strncpy(s,(addrstring+i+1),j-i);
  s[j-i]=0;
  w=atoi(s);
  return(w);
}

int getnode(char *addrstring)
{
  char s[512];
  dword w,i,j;
  w=0;
  i=poschar(addrstring,'/');
  j=poschar(addrstring,'.');
  if (i==0xFFFF) return(0);
  if (j==0xFFFF) j=strlen(addrstring)-1;
  strncpy(s,(addrstring+i+1),j-i);
  s[j-i]=0;
  w=atoi(s);
  return(w);
}

int getpoint(char *addrstring)
{
  char s[512];
  dword w,i,j;
  w=0;
  i=poschar(addrstring,'.');
  if (i != 0xFFFF)
  {
    j=strlen(addrstring)-1;
    strncpy(s,(addrstring+i+1),j-i);
    s[j-i]=0;
    w=atoi(s);
  }
  return(w);
}

// Пеpевод стpоки в адpес
void str2addr(char *buf,taddr *addr)
{ if (buf==NULL) {
          addr->zone=0;
          addr->node=0;
          addr->net=0;
          addr->point=0;
          return ;
                 };

  addr->zone=getzone(buf);
  addr->node=getnode(buf);
  addr->net=getnet(buf);
  addr->point=getpoint(buf);

}

// Сpавнение адpесов
int cmpaddr(taddr addr1,taddr addr2)
{
  if (addr1.node!=addr2.node) return(0);
  if (addr1.net!=addr2.net) return(0);
  if (addr1.zone!=addr2.zone) return(0);
  if (addr1.point!=addr2.point) return(0);
  return(1);
}

// *********************************************************************

byte wordcount(char *s)
{
  byte i,count;
  count=0;
  i=0;
  while (s[i]!=0)
  {
    while ((s[i]!=0) && ((s[i]==' ') || (s[i]==',')|| (s[i]==9) )) i++;
    if (s[i]!=0) count++;
    while ((s[i]!=0) && !((s[i]==' ') || (s[i]==',') || (s[i]==9) )) i++;
  }
  return(count);
}

void extractword(byte n, char *s,char *temp)
{
  byte i,count,len;
  count=0;
  i=0;
  len=0;
  while ( s[i]!=0 && count!=n)
  {
    while ( s[i]!=0 && (s[i]==' ' || s[i]==',' || s[i]==9 )) i++;
    if (s[i]!=0) count++;
    while ( s[i]!=0 && !(s[i]==' ' || s[i]==',' || s[i]==9 ))
    {
      if (count==n) temp[len++]=s[i];
      i++;
    }
  }
  temp[len]=0;
}

dword oldmsgid=0;

#ifdef _MSC_VER
dword msgidgen()
{
  SYSTEMTIME curt;
  dword msgi=0;

  GetSystemTime(&curt);

  curt.wYear%=3;
  msgi|=(dword)curt.wYear<<30;
  msgi|=(dword)curt.wMonth<<26;
  msgi|=(dword)curt.wDay<<21;
  msgi|=(dword)curt.wHour<<16;
  msgi|=(dword)curt.wMinute<<10;
  msgi|=(dword)curt.wSecond<<4;
  msgi|=(dword)curt.wMilliseconds;
  msgi+=rand()%100;
  if (msgi<=oldmsgid) msgi=oldmsgid+1;
  oldmsgid=msgi;
  return (msgi);
}
#else
dword msgidgen()
{
 dword msgi=0;
 struct dosdate_t curdate;
 struct dostime_t curtime;
 _dos_getdate(&curdate);
 _dos_gettime(&curtime);
 curdate.year%=3;
 curtime.hsecond%=15;
 msgi|=(dword)curdate.year<<30;
 msgi|=(dword)curdate.month<<26;
 msgi|=(dword)curdate.day<<21;
 msgi|=(dword)curtime.hour<<16;
 msgi|=(dword)curtime.minute<<10;
 msgi|=(dword)curtime.second<<4;
 msgi|=(dword)curtime.hsecond;
  msgi+=rand()%100;
  if (msgi<=oldmsgid) msgi=oldmsgid+1;
  oldmsgid=msgi;
 return (msgi);
}
#endif

void serialnumber(char *temp)
{
  whl(msgidgen(),temp,16);
}

void createmsgdate(datearray *ds)
{
  time_t now = time(NULL);
  struct tm *date = localtime(&now);
  snprintf(*ds, sizeof *ds, "%02u %s %02u  %02u:%02u:%02u",
           (unsigned)date->tm_mday, months_[date->tm_mon],
           (unsigned)date->tm_year % 100, (unsigned)date->tm_hour,
           (unsigned)date->tm_min, (unsigned)date->tm_sec);
}

void initmsgheader(theader *th)
{
  memset(th,0,sizeof(*th));
}

void writekludges(FILE *f,msgrec mr)
{
  char s[512],s1[512];

  s[0]=0;
  s1[0]=0;

  strcat(s,"\x01MSGID: ");
  addr2str(mr.origaddress,s1);
  strcat(s,s1);
  strcat(s," ");

  serialnumber(s1);
  strcat(s,s1);
  strcat(s,"\x0D");

  if (mr.origaddress.point!=0)
  {
    strcat(s,"\01FMPT ");
    whl(mr.origaddress.point,s1,10);
    strcat(s,s1);
    strcat(s,"\x0D");
  }

  if (mr.destaddress.point!=0)
  {
    strcat(s,"\x01TOPT ");
    whl(mr.destaddress.point,s1,10);
    strcat(s,s1);
    strcat(s,"\x0D");
  }

  strcat(s,"\x01INTL ");
  whl(mr.destaddress.zone,s1,10);
  strcat(s,s1);
  strcat(s,":");
  whl(mr.destaddress.net,s1,10);
  strcat(s,s1);
  strcat(s,"/");
  whl(mr.destaddress.node,s1,10);
  strcat(s,s1);
  strcat(s," ");
  whl(mr.origaddress.zone,s1,10);
  strcat(s,s1);
  strcat(s,":");
  whl(mr.origaddress.net,s1,10);
  strcat(s,s1);
  strcat(s,"/");
  whl(mr.origaddress.node,s1,10);
  strcat(s,s1);
  strcat(s,"\x0D");

  if (mr.flagstring!=NULL)
  {
    strcat(s,"\01FLAGS: ");
    strcat(s,mr.flagstring);
    strcat(s,"\x0D");
  }

  strcat(s,"\x01PID ");
  strcat(s,mr.pid);
  strcat(s,"\x0D");

  fseek(f,190,SEEK_SET);
  fwrite(s,1,strlen(s),f);
}

#ifdef _MSC_VER
void nextmsgname(char *path,char *reslt)
{
  struct find_t dirinfo;
  dword maxname,kt,rc;
  maxname=1;
  tempstring=malloc(256);
  tempstring[0]=0;
  if (path!=NULL)
  {
    strcpy(tempstring,path);
    makenpath(tempstring);
  }
  strcat(tempstring,"*.MSG");

  rc=_findfirst(tempstring,&dirinfo);
  while (!rc)
  {
    kt=atoi(dirinfo.name);
    if (kt>maxname) maxname=kt;
    rc=_findnext(rc,&dirinfo);
  }
  _findclose(rc);

  free(tempstring);
  whl(++maxname,reslt,10);
  strcat(reslt,".msg");
}
#else
void nextmsgname(char *path,char *reslt)
{
  struct find_t dirinfo;
  dword maxname,it,kt,rc;
  maxname=1;
  tempstring=malloc(256);
  tempstring[0]=0;
  if (path!=NULL)
  {
    strcpy(tempstring,path);
    makenpath(tempstring);
  }
  strcat(tempstring,"*.MSG");

  rc=_dos_findfirst(tempstring,_A_NORMAL,&dirinfo);
  while (!rc)
  {
    kt=atoi(dirinfo.name);
    if (kt>maxname) maxname=kt;
    rc=_dos_findnext(&dirinfo);
  }
  #if defined(__OS2__) || defined(__NT__) || defined(DMTIC_POSIX)
  _dos_findclose(&dirinfo);
  #endif
  free(tempstring);
  whl(++maxname,reslt,10);
  strcat(reslt,".msg");
}
#endif

int createmessage(msgrec mr,int deletesource,char *file2get,char *file2place)
// если file2get=NULL то создается пyстое письмо
{
  theader th;
  dword count,mk;
  FILE *f,*sf;
  char s[384],s1[256],s2[60];

  initmsgheader(&th);

  memmove(&th.from,mr.from,strlen(mr.from));
  memmove(&th.dest,mr.to_,strlen(mr.to_));
  memmove(&th.subj,mr.subj,strlen(mr.subj));

  createmsgdate(&th.date);
  th.orignode=mr.origaddress.node;
  th.destnode=mr.destaddress.node;
  th.orignet=mr.origaddress.net;
  th.destnet=mr.destaddress.net;
  th.origzone=mr.origaddress.zone;
  th.destzone=mr.destaddress.zone;
  th.origpoint=mr.origaddress.point;
  th.destpoint=mr.destaddress.point;
  th.attribute=mr.attribute;

  f=fopen(file2place,"wb");
  if (f==NULL) return(errno);

  count=fwrite(&th,1,sizeof(theader),f);
  if (count!=sizeof(theader)) return(errno);

  writekludges(f,mr);

  if (file2get!=NULL)
  {
    sf=fopen(file2get,"rt");
    if (sf==NULL) return(errno);
    while (fgets(s,382,sf))
    {
      mk=strlen(s);
      if (s[mk-1]=='\n') s[mk-1]=13;
      if (s[mk-1]!=13)
      {
        s[mk]=13;
        s[mk+1]=0;
      }
      fputs(s,f);
    }
    fclose(sf);

    if (deletesource) remove(file2get);

    fputc('\x0D',f);
    fputs(mr.tearline,f);
    fputc('\x0D',f);
    strcpy(s1,mr.origin);
    if (posstr(s1," * Ori")==0xFFFF) insertstr(s1," * Origin: ",1);
//    if (posstr(s1,"(")==0xFFFF) {
      strcat(s1," (");
      addr2str(mr.origaddress,s2);
      strcat(s1,s2);
      strcat(s1,")");
//    }
    fputs(s1,f);

  }

  fclose(f);
  return(0);
}


void pinor(dword t1,FILE *f)
{
  fputc((t1 & 0xFF),f);
  fputc(((t1 >> 8) & 0xFF),f);
}


// Создание PKT-файла (Type 2+)
int createpacket(msgrec mr,char *file2get,char *file2place,
                  char *pktarea,char *password, taddr fake)
{
  FILE *f,*sf;
  dword mk,lpop;
  time_t x;
  struct tm *ttime;
  char thdate[20],tst1[256],tst2[60];

  memset(thdate,0,20);

  f=fopen(file2place,"wb");
  if (f==NULL) return(errno);

  time(&x);
  ttime=localtime(&x);

  // Создание заголовка пакета (Type 2+)

  pinor(fake.node,f);
  pinor(mr.destaddress.node,f);
  pinor(ttime->tm_year,f);
  pinor(ttime->tm_mon,f);
  pinor(ttime->tm_mday,f);
  pinor(ttime->tm_hour,f);
  pinor(ttime->tm_min,f);
  pinor(ttime->tm_sec,f);
  fputc(0,f);fputc(0,f);
  fputc(2,f);fputc(0,f);

  if (fake.point!=0)
    pinor(-1,f);
  else
    pinor(fake.net,f);

  pinor(mr.destaddress.net,f);

  fputc(0,f);fputc(0,f);           // Product Code & Revision

  for (lpop=0;lpop<8;lpop++) fputc(password[lpop],f);

  pinor(fake.zone,f);
  pinor(mr.destaddress.zone,f);

  if (fake.point!=0)     // AuxNet
    pinor(fake.net,f);
  else pinor(0,f);

  fputc(0,f);fputc(1,f);
  fputc(0,f);fputc(0,f);
  fputc(1,f);fputc(0,f);

  pinor(fake.zone,f);
  pinor(mr.destaddress.zone,f);

  pinor(fake.point,f);
  pinor(mr.destaddress.point,f);

  fputc(0,f);fputc(0,f);
  fputc(0,f);fputc(0,f);

  // Записываем заголовок письма в пакете

  fputc(2,f);fputc(0,f);
  pinor(mr.origaddress.node,f);
  pinor(mr.destaddress.node,f);
  pinor(mr.origaddress.net,f);
  pinor(mr.destaddress.net,f);
  pinor(mr.attribute,f);
  fputc(0,f);fputc(0,f);
  createmsgdate(&thdate);
  fputs(thdate,f); fputc(0,f);
  fputs(mr.to_,f); fputc(0,f);
  fputs(mr.from,f); fputc(0,f);
  fputs(mr.subj,f); fputc(0,f);
  fputs("AREA:",f); fputs(pktarea,f); fputc('\x0D',f);

  addr2str(mr.origaddress,tst1);
  fputs("\x01MSGID: ",f); fputs(tst1,f); fputc(' ',f);

  serialnumber(tst1);
  fputs(tst1,f); fputc('\x0D',f);
  fputs("\x01PID: ",f); fputs(mr.pid,f);fputc('\x0D',f);

  sf=NULL;
  sf=fopen(file2get,"rt");
  if (sf!=NULL)
  {
    while (fgets(tst1,256,sf)!=NULL)
    {
      mk=strlen(tst1);
      if (tst1[mk-1]=='\n') tst1[mk-1]=13;
      if (tst1[mk-1]!=13)
      {
        tst1[mk]=13;
        tst1[mk+1]=0;
      }
      fputs(tst1,f);
    }
    fclose(sf);
  }

  fputc('\x0D',f);
  fputs(mr.tearline,f);
  fputc('\x0D',f);
  strcpy(tst1,mr.origin);
  if (posstr(tst1," * Ori")==0xFFFF) insertstr(tst1," * Origin: ",1);
//  if (posstr(tst1,"(")==0xFFFF)
//  {
    strcat(tst1," (");
    addr2str(mr.origaddress,tst2);
    strcat(tst1,tst2);
    strcat(tst1,")");
//  }
  fputs(tst1,f);
  fputc('\x0D',f);
  if (mr.origaddress.point==0)
  {
    fputs("SEEN-BY: ",f);
    whl(mr.origaddress.net,tst1,10);
    fputs(tst1,f);fputc('/',f);
    whl(mr.origaddress.node,tst1,10);
    fputs(tst1,f);fputc('\x0D',f);
    fputs("\x01PATH: ",f);
    whl(mr.origaddress.net,tst1,10);
    fputs(tst1,f);fputc('/',f);
    whl(mr.origaddress.node,tst1,10);
    fputs(tst1,f);fputc('\x0D',f);
  }

  fputc(0,f);
  fclose(f);
  return(0);
}

// Дозапись в PKT-файл дополнительной инфоpмации
int add2pkt(msgrec mr,char *file2get,char *file2place, char *pktarea)
{
  FILE *f,*sf;
  dword mk;
  time_t x;
  struct tm *ttime;
  char thdate[20],tst1[256],tst2[60];

  memset(thdate,0,20);

  f=fopen(file2place,"ab");
  if (f==NULL) return(errno);

  time(&x);
  ttime=localtime(&x);

  // Записываем заголовок письма в пакете

  fputc(2,f);fputc(0,f);
  pinor(mr.origaddress.node,f);
  pinor(mr.destaddress.node,f);
  pinor(mr.origaddress.net,f);
  pinor(mr.destaddress.net,f);
  pinor(mr.attribute,f);
  fputc(0,f);fputc(0,f);
  createmsgdate(&thdate);
  fputs(thdate,f); fputc(0,f);
  fputs(mr.to_,f); fputc(0,f);
  fputs(mr.from,f); fputc(0,f);
  fputs(mr.subj,f); fputc(0,f);
  fputs("AREA:",f); fputs(pktarea,f); fputc('\x0D',f);

  addr2str(mr.origaddress,tst1);
  fputs("\x01MSGID: ",f); fputs(tst1,f); fputc(' ',f);

  serialnumber(tst1);
  fputs(tst1,f); fputc('\x0D',f);
  fputs("\x01PID: ",f); fputs(mr.pid,f);fputc('\x0D',f);

  sf=NULL;
  sf=fopen(file2get,"rt");
  if (sf!=NULL)
  {
    while (fgets(tst1,256,sf)!=NULL)
    {
      mk=strlen(tst1);
      if (tst1[mk-1]=='\n') tst1[mk-1]=13;
      if (tst1[mk-1]!=13)
      {
        tst1[mk]=13;
        tst1[mk+1]=0;
      }
      fputs(tst1,f);
    }
    fclose(sf);
  }

  fputc('\x0D',f);
  fputs(mr.tearline,f);
  fputc('\x0D',f);
  strcpy(tst1,mr.origin);
  if (posstr(tst1," * Ori")==0xFFFF) insertstr(tst1," * Origin: ",1);
//  if (posstr(tst1,"(")==0xFFFF)
//  {
    strcat(tst1," (");
    addr2str(mr.origaddress,tst2);
    strcat(tst1,tst2);
    strcat(tst1,")");
//  }
  fputs(tst1,f);
  fputc('\x0D',f);
  if (mr.origaddress.point==0)
  {
    fputs("SEEN-BY: ",f);
    whl(mr.origaddress.net,tst1,10);
    fputs(tst1,f);fputc('/',f);
    whl(mr.origaddress.node,tst1,10);
    fputs(tst1,f);fputc('\x0D',f);
    fputs("\x01PATH: ",f);
    whl(mr.origaddress.net,tst1,10);
    fputs(tst1,f);fputc('/',f);
    whl(mr.origaddress.node,tst1,10);
    fputs(tst1,f);fputc('\x0D',f);
  }

  fputc(0,f);
  fclose(f);
  return(0);
}

// Запись в PKT-файл заключительной секции
int closepkt(char *pktfile)
{
  FILE *f;
  f=fopen(pktfile,"ab");
  if (f==NULL) return(errno);
  fputc(0,f);      
  fputc(0,f);
  fclose(f);
  return(0);
}

//  **************************** Блок чтения .MSG

void freemsgread(msgread *mr)
{
  clearcollect(mr->msgtext,free);
  free(mr);
}

// 0 - yдачно, errno - код ошибки
int openmsg(pchar fname,msgread *mr)
{
  theader th;
  FILE *fp;
  pchar tempstr;
  char  tst1[1024];
  int  kl;
  dword cnt;

  fp=fopen(fname,"rb");
  if (fp==NULL) return(errno);

  fread(&th,1,sizeof(theader),fp);

  strcpy(mr->from,th.from);
  strcpy(mr->dest,th.dest);
  strcpy(mr->subj,th.subj);

  mr->origaddr.net=th.orignet;
  mr->origaddr.node=th.orignode;
  mr->destaddr.net=th.destnet;
  mr->destaddr.node=th.destnode;

  tst1[0]=0;
  cnt=0;
  mr->msgtext=NULL;

  while ( (kl=fgetc(fp))!=EOF)
  {
    if ((kl!=10) && (kl!=13) && (kl!=0) && (cnt<1020))
    {
      tst1[cnt++]=kl;
      continue;
    }

    // пpочитали стpокy
    if (cnt==0) continue;

    tst1[cnt]=0;
    strmalcpy(&tempstr,tst1);

    if (mr->msgtext==NULL) newcollect(&(mr->msgtext),tempstr);
    else addcollect2end(mr->msgtext,tempstr);

    cnt=0;
    if ((kl!=10) && (kl!=13) && (kl!=0))
    {
      tst1[0]=kl;
      tst1[1]=0;
      cnt=1;
    }
  }

  fclose(fp);

  return(0);
}

void retrieveaddr(msgread *mr)
{
  pcollect cr;
  char tst1[1024],tst2[256];
  dword k,t;
  taddr tempad;
  cr=mr->msgtext;
  while (cr!=NULL)
  {
    if (strlen((pchar)(cr->data))>1000)
    {
      cr=cr->next;
      continue;
    }
    strcpy(tst1,(pchar)(cr->data));
    if (tst1[0]==1) 
    {
      k=poschar(tst1,' ');
      if ((k==0xFFFF) || (k>1024)) 
      {
        cr=cr->next;
        continue;
      }
      strncpy(tst2,tst1,k);
      tst2[k]=0;
      upcasestr(tst2);
      deletestr(tst1,1,k);
      delfirstspace(tst1);
      // какой же кладжик нам попался?
      if (strcmp(tst2,"\01TOPT")==0) mr->destaddr.point=atol(tst1);
      if (strcmp(tst2,"\01FMPT")==0) mr->origaddr.point=atol(tst1);
      if (strcmp(tst2,"\01INTL")==0)
      {
        k=poschar(tst1,' ');
        if (k==0xFFFF)
        {
          cr=cr->next;
          continue;
        }
        tst1[k]=0;
        str2addr(tst1,&tempad);
        if ((tempad.zone) && (tempad.net))
        {
          mr->destaddr.zone=tempad.zone;
          mr->destaddr.node=tempad.node;
          mr->destaddr.net=tempad.net;
        }
        tst1[k]=32;
        str2addr(tst1+k+1,&tempad);
        if ((tempad.zone) && (tempad.net))
        {
          mr->origaddr.zone=tempad.zone;
          mr->origaddr.node=tempad.node;
          mr->origaddr.net=tempad.net;
        }
      }
      if (strcmp(tst2,"\01MSGID:")==0)
      {
        k=poschar(tst1,' ');
        if (k==0xFFFF)
        {
          cr=cr->next;
          continue;
        }
        strncpy(tst2,tst1,k);
        tst2[k]=0;
       
        k=poschar(tst2,'@');
        if (k!=0xFFFF) tst2[k]=0;

        str2addr(tst2,&tempad);
        if ((tempad.zone) && (tempad.net))
        {
          mr->origaddr.zone=tempad.zone;
          mr->origaddr.node=tempad.node;
          mr->origaddr.net=tempad.net;
          mr->origaddr.point=tempad.point;
        }
      }

    }                                           // if (tst1[0]==1)

    cr=cr->next;
  }

  if (mr->destaddr.zone==0) mr->destaddr.zone=mr->origaddr.zone;
}

// 0xFF2 - ошибка в адpесах
int readmsg(pchar fname,msgread *mr)
{
  dword checkread;
  // пpовеpка, что пеpедали ноpмальные паpаметpы
  if (mr==NULL) return 0;
  if (fname==NULL) return 0;
  initaddr(&(mr->origaddr));
  initaddr(&(mr->destaddr));
  mr->msgtext=NULL;
  checkread=openmsg(fname,mr);
  if (checkread!=0) return(checkread);
  retrieveaddr(mr);
  return(0);
}

#endif