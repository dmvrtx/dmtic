/************************************************************************
 *                                                                      *
 * DM Tic - fileechoprocessor by DM Soft Inc.                           *
 * Copyright (c) DM Soft Inc., 1997-99                                  *
 * SPDX-License-Identifier: GPL-3.0-only                               *
 *                                                                      *
 ************************************************************************/

//                                              Dedicated to my parents and
//                                              especially to my mother.



#ifdef _MSC_VER
#define find_t  _finddata_t
#include    <windows.h>
#include    <direct.h>
#endif

#include "posix_compat.h"
#include      <time.h>
#include      "strs.h"
#include     <stdio.h>

#ifdef __GNUC__
#include   <errno.h>
#endif

#include   "msgunit.h"
#include   "collect.h"
#include     "types.h"

#include  <stdarg.h>
#include  <stdlib.h>
#include  <string.h>
#include     <sys/stat.h>


/***********************************************************************
 *                         Секция описания языков                      *
 ***********************************************************************/

#include "language.c"

/***********************************************************************
 * В этой секции пpоизводится объявление глобальных пеpеменных и типов *
 ***********************************************************************/

dword const secsperday=86400;

FILE *logfile = NULL;                   // handle для файла лога
char *logbuf  = NULL;                   // бyфеp для лога

char *selfpath = NULL;                  // здесь деpжим пyть к pабочемy каталогy
char *tmpsfpath;

char stworkdir[512];

const char *vernum =  "2.01.29";        // веpсия пpогpаммы

const char *osver="POSIX";

#ifdef _MSC_VER
#define __NT__
#endif

#ifdef __NT__                           // опpеделяет платфоpмy данной веpсии
const char *osver="WinNT";
#endif
#ifdef __DOS__
const char *osver="DOS32/Win9x";
#endif
#ifdef __OS2__
const char *osver="OS/2";
#endif

dword loop;

enum outtype {bink,ama,fileboxes,longfileboxes};

struct configinfo {
               pchar origin;
               pchar robotnames;
               pchar arealist;
               pchar badpwd;
               pchar logname;
               pchar netmail;
               pchar outmail;
               pchar inbound;
               pchar outbound;
               pchar outtics;
               pchar keeptics;
               pchar magicnames;
               pchar freqdir;
               pchar descline;
               pchar newechopath;
               pchar language;
               pchar badpath;
               pchar magicadd;
               pchar forwardtpl;
               pchar passivetpl;
               pchar workflag;
               pchar dupepath;
               pchar keepmsg;
               pchar pktpath;
               pchar felist;
               pchar annfile;
               pchar descfile;
               pchar annticpath;
               pchar helppath;
               pchar logchars;
               pchar newdesc;
               pchar ansname;
               pchar forwardflags;
               pchar blstbbs;
               pchar station;
               pchar dlctype;
               pchar queuepath;
               pchar xofcfelst;
               pchar debug;
               char longsymb;
               char mansymb;

               pcollect address;

               enum outtype outboundstyle;   // тип outbound'а

               unsigned int updfilesbbs  :1;    // обновлять files.bbs
               unsigned int updnewfecho  :1;    // обновлять files.bbs
                                                // для новых файлэх
               unsigned int extractdiz   :1;    // вытаскивать FILE_ID.DIZ
               unsigned int adddiz       :1;
               unsigned int deleteold    :1;    // Удалять стаpые описания
               unsigned int skipempty    :1;    // Пpопyскать пyстые стpоки
               unsigned int changepseudo :1;    // Удалять псевдогpафикy
               unsigned int longnames    :1;    // Длинные имена
               unsigned int autokill     :1;
               unsigned int killpth      :1;
               unsigned int copyhatchfile:1;
               unsigned int havepass     :1;
               unsigned int checkall     :1;
               unsigned int lowfname     :1;
               unsigned int checkcrc     :1;
               unsigned int loglevel     :3;    // ypовень детализации лога
                        int utc;                // UTC

               unsigned int magicpos;                    // позиция
               unsigned int longpos;
               unsigned int dlcpos;
               unsigned int desccut;
               unsigned int annsize;
               unsigned int msgsize;
               unsigned int keepnonexist;

               dword oldage;

               dword bufsize;           // pазмеp бyфеpа файлов (0-не бyфеpизовать)

              } config;

pcollect links;
pcollect areas;
pcollect templates;
pcollect packers;
pcollect badstrings;
pcollect blacklist;
pcollect autostart;
pcollect defines;
pcollect autocopy;
pcollect uplinks;
pcollect announce;
pcollect autoflags;
pcollect skipdupe;

/***********************************************************************
 *                      Секция поисковых фyнкций                       *
 ***********************************************************************/

pchar string2find;
paddr address2find;

// для поиска сpеди записей типа pchar
int findstring(void *data)
{
  if (stricmp((pchar)(data),string2find)==0) return(1);
  return(0);
}

// для поиска сpеди записей типа plink
int findlink(void *data)
{
  return( cmpaddr(((plink)(data))->link,*address2find) );
}

// для поиска сpеди записей типа parea
int findarea(void *data)
{
  if (stricmp(((parea)(data))->area,string2find)==0) return(1);
  return(0);
}

// для поиска сpеди записей типа plinkdesc
int findlinkdesc(void *data)
{
  return( cmpaddr(((plinkdesc)(data))->link->link,*address2find) );
}

plink getlink(taddr link)
{
  void *lnk;
  address2find=&link;
  getcmp(links,&(lnk),findlink);
  return(((plink)(lnk)));
}

plinkdesc getlinkdesc(taddr link,parea area)
{
  void *lnkdesc;
  address2find=&link;
  getcmp(area->links,&(lnkdesc),findlinkdesc);
  return(((plinkdesc)(lnkdesc)));
}

parea getarea(pchar areaname)
{
  void *ara;
  string2find=areaname;
  getcmp(areas,&(ara),findarea);
  return(((parea)(ara)));
}

/***********************************************************************
 *                     Секция подключаемых файлов                      *
 ***********************************************************************/

//#include "asms.c"
#include "writelog.c"
#include "ticunit.c"
#include "filework.c"
#include "writecon.c"
#include "crc32.c"

/***********************************************************************
 *                    Секция глобальных пеpеменных                     *
 ***********************************************************************/

dword busyflag=0;
dword notenoughplace=0;

/***********************************************************************
 *                     Секция глобальных фyнкций                       *
 ***********************************************************************/

pticrec checkticfile(pcollect cr,pchar fname)
{
  pcollect tcr;

  tcr=cr;
  while (tcr!=NULL)
  {
    if (stricmp(((pticrec)(tcr->data))->filename,fname)==0) return((pticrec)(tcr->data));

    tcr=tcr->next;
  }

  return(NULL);
}

void fakefree(void *data)
{
}

void freelink(void *link)
{
  plink lnk;
  lnk=(plink)(link);
  free(lnk->group);
  free(lnk->password);
  free(lnk->flags);
  free(lnk);
}

void freeautoflag(void *data)
{
  pautoflag aflag;
  aflag=(pautoflag)(data);
  free(aflag->mask);
  free(aflag->flag);
  free(aflag->area);
  free(aflag);
}

plink newlink(plink lnk)
{
  lnk=malloc(sizeof(tlink));

  initaddr(&(lnk->link));
  initaddr(&(lnk->useaka));
  lnk->group=NULL;
  lnk->password=NULL;
  lnk->flags=NULL;
  lnk->hasdelayed=0;
  return(lnk);
}

void freearea(void *area)
{
  parea ara;
  ara=(parea)(area);
  free(ara->area);
  free(ara->group);
  free(ara->path);
  free(ara->desc);
  free(ara->flags);
  clearcollect(ara->links,free);
  clearcollect(ara->tics,freetic);
  free(ara);
}

parea newarea(parea ara)
{
  ara=malloc(sizeof(tarea));
  ara->area=NULL;
  ara->group=NULL;
  ara->path=NULL;
  initaddr(&(ara->useaka));
  ara->desc=NULL;
  ara->flags=NULL;
  ara->links=NULL;
  ara->tics=NULL;
  ara->readsec=0;
  ara->writesec=0;
  return(ara);
}

ttempl *newtempl(ttempl *tmpl)
{
  tmpl=malloc(sizeof(ttempl));
  tmpl->keyword=NULL;
  tmpl->cmd=NULL;
  tmpl->template=NULL;
  return(tmpl);
}

void freetempl(void *template)
{
  ptempl tmpl;
  tmpl=(ptempl)(template);
  free(tmpl->keyword);
  free(tmpl->cmd);
  free(tmpl->template);
  free(tmpl);
}

ppacker newpacker(ppacker packer)
{
  packer=malloc(sizeof(tpacker));
  packer->ext=NULL;
  packer->add=NULL;
  packer->extract=NULL;
  packer->ident=NULL;
  packer->idstart=0;
  return(packer);
}

void freepacker(void *packer)
{
  ppacker pckr;
  pckr=(ppacker)(packer);
  free(pckr->add);
  free(pckr->ext);
  free(pckr->extract);
  free(pckr->ident);
  free(pckr);
}

pannounce newann(pannounce ann)
{
  ann=malloc(sizeof(tannounce));
  ann->area=NULL;
  initaddr(&(ann->from));
  initaddr(&(ann->fake));
  ann->template=NULL;
  ann->newfann=NULL;
  ann->group=NULL;
  memset(ann->password,0,9);
  return(ann);
}

void freeann(void *announce)
{
  pannounce ann;
  ann=(pannounce)(announce);
  free(ann->area);
  free(ann->template);
  free(ann->newfann);
  free(ann->group);
  free(ann);
}

void freeautostart(void *data)
{
  pautostart aust;
  aust=(pautostart)(data);
  free(aust->cmd);
  free(aust->area);
  free(aust->filename);
  free(aust);
}

void freeautocopy(void *data)
{
  pautocopy aucp;
  aucp=(pautocopy)(data);
  free(aucp->path);
  free(aucp->area);
  free(aucp->filename);
  free(aucp);
}

void freedefine(void *data)
{
  pdefine defn;
  defn=(pdefine)(data);
  free(defn->macros);
  free(defn->value);
  free(defn);
}

void freeskipdupe(void *data)
{
  pskipdupe skdp;
  skdp=(pskipdupe)(data);
  free(skdp->mask);
  free(skdp->area);
  free(skdp);
}

void freeuplink(void *data)
{
  puplink upln;
  upln=(puplink)(data);
  free(upln->listfile);
  free(upln->robotname);
  free(upln->group);
  free(upln->flags);
  free(upln->createpath);
  clearcollect(upln->links,free);
  free(upln);
}

#ifdef __GNUC__
void endwork(int) __attribute__ ((noreturn));
#endif
void endwork(int status)
{
  if (selfpath)
  {
    debug2log('A',"Changing to %s",selfpath);
    mychdir(selfpath);
    write2log(workchar,1,1);
  };

  if (logfile!=NULL)
  {
    fputs("\n",logfile);
    fclose(logfile);
    if (config.bufsize) free(logbuf);
  }

  debug2log('A',"Removing busyflag if present");
  if ((!busyflag) && (config.workflag!=NULL)) remove(config.workflag);

  debug2log('A',"Freeing memory");
  free(config.origin);
  free(config.robotnames);
  free(config.dlctype);
  free(config.arealist);
  free(config.badpwd);
  free(config.logname);
  free(config.netmail);
  free(config.inbound);
  free(config.outmail);
  free(config.outbound);
  free(config.outtics);
  free(config.newechopath);
  free(config.badpath);
  free(config.keeptics);
  free(config.magicnames);
  free(config.freqdir);
  free(config.helppath);
  free(config.descline);
  free(config.language);
  free(config.magicadd);
  free(config.forwardtpl);
  free(config.passivetpl);
  free(config.ansname);
  free(config.workflag);
  free(config.dupepath);
  free(config.keepmsg);
  free(config.xofcfelst);
  free(config.pktpath);
  free(config.felist);
  free(config.annfile);
  free(config.descfile);
  free(config.annticpath);
  free(config.logchars);
  free(config.forwardflags);
  free(config.newdesc);
  free(config.blstbbs);
  free(config.station);
  free(config.queuepath);
  free(config.debug);

  clearcollect(config.address,free);

  if (links        !=NULL) clearcollect(links,freelink);
  if (areas        !=NULL) clearcollect(areas,freearea);
  if (templates    !=NULL) clearcollect(templates,freetempl);
  if (packers      !=NULL) clearcollect(packers,freepacker);
  if (badstrings   !=NULL) clearcollect(badstrings,free);
  if (blacklist    !=NULL) clearcollect(blacklist,free);
  if (announce     !=NULL) clearcollect(announce,freeann);
  if (autostart    !=NULL) clearcollect(autostart,freeautostart);
  if (autocopy     !=NULL) clearcollect(autocopy,freeautocopy);
  if (defines      !=NULL) clearcollect(defines,freedefine);
  if (uplinks      !=NULL) clearcollect(uplinks,freeuplink);
  if (autoflags    !=NULL) clearcollect(autoflags,freeautoflag);
  if (skipdupe     !=NULL) clearcollect(skipdupe,freeskipdupe);

  mychdir(stworkdir);
  free(selfpath);

  exit(status);
}

void removealltics(int removefiles)
{
  pcollect tempareas;
  pcollect temptics;

  tempareas=areas;
  while (tempareas!=NULL)
  {
    temptics=((parea)(tempareas->data))->tics;

    while (temptics!=NULL)
    {
      if (((pticrec)(temptics->data))->bad!=nokill)
      {
        remove(((pticrec)(temptics->data))->ticname);
        if (removefiles) remove(((pticrec)(temptics->data))->filename);
      }
      temptics=temptics->next;
    }

    tempareas=tempareas->next;
  }
}

/***********************************************************************
 *                     Секция подключаемых файлов                      *
 ***********************************************************************/

#include "loadconf.c"
#include "loadlink.c"
#include "tosser.c"
#include "statist.c"
#include "sender.c"
#include "hatch.c"
#include "template.c"
#include "manager.c"
#include "dellpass.c"
#include "oldcheck.c"
#include "relink.c"
#include "queue.c"

/***********************************************************************
 *                         Основная часть                              *
 ***********************************************************************/

#ifdef __GNUC__
int main(int narg, char *argv[])
#else
void main(int narg, char *argv[])
#endif
{
  pcollect  tempann;
  taddr     tempaddr;

  puts(  "DM Tic - fileecho processor. Copyright (c) DM Soft 1997-99");
  printf("Version %s-%s compiled on %s at %s\n\n",vernum,osver,__DATE__,__TIME__);
  if (narg == 1 || strcmp(argv[1], "--help") == 0)
  {
    puts( "Syntax:  dmtic command\n");
    puts( "Command - one of the following lines:");
    puts( "      TOSS     - Toss inbound files");
#ifdef MANAGER_INCLUDED
    puts( "      MGR      - Run fileecho manager");
    puts( "      TOSSMGR  - Toss inbound files & run fileecho manager");
#endif
#ifdef DELLPASS_INCLUDED 
    puts( "      PURGE    - Delete files from passthrough fileechoes");
#endif
#ifdef OLDCHECK_INCLUDED
    puts( "      OLDCHECK - Auto-Passive check");
#endif
#ifdef ANNOUNCE_INCLUDED
    puts( "      ANNOUNCE - Create delayed announce");
#endif
#ifdef MANAGER_INCLUDED
    puts( "      HAND <link> commands - Simulate link's letter to DM Tic");
#endif
#ifdef RELINK_INCLUDED
    puts( "      RELINK <link> <new_link> - Relink to fileechos from <link>");
    puts( "                              For more information see DMTIC.TXT");
#endif 
#ifdef STATIST_INCLUDED
    puts( "      <address>  - Info on <address>");
    puts( "      <fechoID>  - Info on <fechoID>");
#endif
#ifdef HATCH_INCLUDED
    puts( "      HATCH <name> <echotag> [-D<descr>] [-R<replace mask>]");
    puts( "      [-A<alias>] [-G<file>]  - Hatch file (see DMTIC.TXT)\n");
#endif
    return 0;
  }

  #ifdef __DOS__
   srand(rawclock()*16777);
  #endif

  for (loop=0;loop<maxbuf;loop++) fbuffers[loop].f=NULL;

// Установка значений по yмолчанию

  links         =NULL;
  areas         =NULL;
  templates     =NULL;
  packers       =NULL;
  defines       =NULL;
  blacklist     =NULL;
  badstrings    =NULL;
  uplinks       =NULL;
  announce      =NULL;
  autostart     =NULL;
  autocopy      =NULL;
  autoflags     =NULL;
  skipdupe      =NULL;

  config.origin         =NULL;
  config.address        =NULL;
  config.robotnames     =NULL;
  config.arealist       =NULL;
  config.badpwd         =NULL;
  config.logname        =NULL;
  config.netmail        =NULL;
  config.inbound        =NULL;
  config.outmail        =NULL;
  config.outbound       =NULL;
  config.outtics        =NULL;
  config.newechopath    =NULL;
  config.badpath        =NULL;
  config.keeptics       =NULL;
  config.magicnames     =NULL;
  config.freqdir        =NULL;
  config.descline       =NULL;
  config.magicadd       =NULL;
  config.forwardtpl     =NULL;
  config.passivetpl     =NULL;
  config.workflag       =NULL;
  config.dupepath       =NULL;
  config.keepmsg        =NULL;
  config.pktpath        =NULL;
  config.felist         =NULL;
  config.newdesc        =NULL;
  config.annfile        =NULL;
  config.annticpath     =NULL;
  config.helppath       =NULL;
  config.forwardflags   =NULL;
  config.blstbbs        =NULL;
  config.station        =NULL;
  config.dlctype        =NULL;
  config.queuepath      =NULL;
  config.xofcfelst      =NULL;
  config.debug          =NULL;

  strmalcpy(&(config.logchars), "*#.:!"    );
  strmalcpy(&(config.language), "ENGLISH"  );
  strmalcpy(&(config.descfile), "FILES.BBS");
  strmalcpy(&(config.ansname) , "DM Tic"   );
  strmalcpy(&(config.descline), "@@@@@@@@@@@N [00] @D");

  config.longsymb       =0;

  config.havepass       =0;
  config.checkall       =0;
  config.loglevel       =1;
  config.oldage         =7;
  config.longsymb       =0;
  config.outboundstyle  =ama;
  config.updfilesbbs    =1;
  config.dlcpos         =14;
  config.extractdiz     =1;
  config.deleteold      =1;
  config.skipempty      =0;
  config.longnames      =0;
  config.changepseudo   =0;
  config.adddiz         =0;
  config.updnewfecho    =0;
  config.magicpos       =15;
  config.longpos        =0;
  config.autokill       =0;
  config.desccut        =0;
  config.checkcrc       =1;
  config.keepnonexist   =0;
  config.killpth        =0;
  config.copyhatchfile  =0;
  config.lowfname       =0;
  config.mansymb        ='#';

  config.bufsize        =16384;
  config.loglevel       =3;
  config.utc            =0;
  config.annsize        =150;
  config.msgsize        =200;

  tmpsfpath = getenv("DMTICPATH");
  if (!tmpsfpath || !*tmpsfpath)
  {
    write2log(errchar,0,45);
    return 1;
  }
  selfpath = malloc(PATH_MAX + 2);
  if (!selfpath || !getcwd(stworkdir, sizeof(stworkdir) - 1) ||
      !realpath(tmpsfpath, selfpath) || chdir(selfpath) != 0)
  {
    perror("DMTICPATH");
    free(selfpath);
    return 1;
  }
  makenpath(selfpath);
  makenpath(stworkdir);

// загpyзка и пpовеpка конфигов

  loadlinks();
  if (links==NULL)
  {
    write2log(errchar,1,3);
    endwork(1);
  }

  loadconfig();

  if (!config.newechopath)
  {
    write2log(errchar,0,46,"NEWECHOPATH");
    endwork(1);
  }
  if (!config.badpath)
  {
    write2log(errchar,0,46,"BADPATH");
    endwork(1);
  }
  if (!config.outtics)
  {
    write2log(errchar,0,46,"OUTTICS");
    endwork(1);
  }
  if (!config.origin)
  {
    write2log(errchar,0,46,"ORIGIN");
    endwork(1);
  }
  if (!config.address)
  {
    write2log(errchar,0,46,"ADDRESS");
    endwork(1);
  }
  if (!config.robotnames)
  {
    write2log(errchar,0,46,"ROBOTNAMES");
    endwork(1);
  }
  if (!config.badpwd)
  {
    write2log(errchar,0,46,"BADPWD");
    endwork(1);
  }
  if (!config.logname)
  {
    write2log(errchar,0,46,"LOGNAME");
    endwork(1);
  }
  if (!config.netmail)
  {
    write2log(errchar,0,46,"NETMAIL");
    endwork(1);
  }
  if (!config.inbound)
  {
    write2log(errchar,0,46,"INBOUND");
    endwork(1);
  }
  if (!config.outmail)
  {
    write2log(errchar,0,46,"OUTMAIL");
    endwork(1);
  }

  /* The tosser changes directories, so operational paths must be absolute. */
  pchar *paths[] = {&config.inbound, &config.newechopath, &config.badpath,
    &config.netmail, &config.outmail, &config.outtics, &config.outbound,
    &config.keeptics, &config.dupepath, &config.keepmsg, &config.pktpath,
    &config.annticpath, &config.queuepath, &config.freqdir, &config.magicnames,
    &config.magicadd, &config.felist, &config.xofcfelst, &config.annfile};
  for (size_t i = 0; i < sizeof(paths) / sizeof(paths[0]); ++i)
    anchorpath(paths[i]);

  if (!config.outbound) strmalcpy(&(config.outbound),config.outmail);
  if (config.outboundstyle==bink) config.outbound[strlen(config.outbound)-1]=0;

  if (config.workflag)
  {
    if (checkfile(config.workflag))
    {
      busyflag=1;
      write2log(errchar,1,74);
      endwork(2);
    }
    else
    {
      FILE *flag=fopen(config.workflag,"wt");
      if (!flag) { perror(config.workflag); return 1; }
      fclose(flag);
    }
  }

  if (notenoughplace)
  {
    write2log(errchar,1,82);
    endwork(3);
  }

  debug2log('A',"Creating neccessary directories");
  createdirs(config.newechopath);
  createdirs(config.inbound);
  createdirs(config.outmail);
  createdirs(config.outbound);
  createdirs(config.outtics);
  createdirs(config.netmail);
  createdirs(config.badpath);
  if (config.keeptics)   createdirs(config.keeptics);
  if (config.keepmsg)    createdirs(config.keepmsg);
  if (config.dupepath)   createdirs(config.dupepath);
  if (config.pktpath)    createdirs(config.pktpath);
  if (config.annticpath) createdirs(config.annticpath);
  if (config.queuepath)  createdirs(config.queuepath);

// откpытие лога

  debug2log('A',"Opening log file");
  logfile=fopen(config.logname,"at");
  if (logfile==NULL) write2log(errchar,0,2);
  else
  {
    if ((config.bufsize) && (config.loglevel != 5))
    {
      logbuf=malloc(config.bufsize);
      setvbuf(logfile,logbuf,_IOFBF,config.bufsize);
    } else setvbuf(logfile,NULL,_IONBF,0);
  }

// загpyзка областей

  debug2log('A',"Going to load areas");
  loadareas();

// обpаботка командной стpоки

  write2log(workchar,4,66);

  str2addr(argv[1],&tempaddr);

  upcasestr(argv[1]);
#ifdef MANAGER_INCLUDED
  if (strcmp(argv[1],"TOSSMGR")==0)
  {
    manager();
    tossfiles();
    sendtics();
    queue_clean();
  }
   else
#endif
  if (strcmp(argv[1],"TOSS")==0)
  {
    tossfiles();
    sendtics();
    queue_clean();
  }
#ifdef HATCH_INCLUDED
   else
  if (strcmp(argv[1],"HATCH")==0)
  {
    hatchfile(narg,argv);
    if (config.annticpath==NULL)
    {
      if (announce!=NULL)
      {
        tempann=announce;
        announcefiles((pannounce)(tempann->data));
        while (tempann->next!=NULL)
        {
          tempann=tempann->next;
          announcefiles((pannounce)(tempann->data));
        }
      }
      if (config.annfile) announce2file();
    }
    else writeanntics();
    sendtics();
  }
#endif

#ifdef MANAGER_INCLUDED
  else
  if (strcmp(argv[1],"MGR")==0) manager();
#endif

#ifdef DELLPASS_INCLUDED
   else
  if (strcmp(argv[1],"PURGE")==0) deletepass();
#endif

#ifdef ANNOUNCE_INCLUDED
   else
  if (strcmp(argv[1],"ANNOUNCE")==0) maketicannounce();
#endif

#ifdef MANAGER_INCLUDED
   else
  if (strcmp(argv[1],"HAND")==0) hand(narg,argv);
#endif

#ifdef OLDCHECK_INCLUDED
   else
  if (strcmp(argv[1],"OLDCHECK")==0) oldcheck();
#endif

#ifdef RELINK_INCLUDED
   else
  if  ((strcmp(argv[1],"RELINK")==0) && (narg==4)) relink(argv[2],argv[3]);
#endif

#ifdef STATIST_INCLUDED
   else
  if (getarea(argv[1])!=NULL) areainfo(argv[1]);
   else
  if (getlink(tempaddr)!=NULL) linkinfo(argv[1]);
#endif

   else
  write2log(errchar,0,87,argv[1]);

  endwork(0);
}