#define errchar '!'
#define ticchar ':'
#define workchar '#'
#define filechar '.'
#define manchar '*'
#define hatchchar '+'

char logtmpstr[256],logfilstr[256];

void write2log(char ertp,unsigned int level,dword textnum,...)
{
  time_t currenttime;
  dword wrbytes,lvar;
  char *fmt;
  va_list args;

  if (level>config.loglevel) return;
  if (config.logchars==NULL) return;
  wrbytes=0;
  lvar=0;
  while (config.logchars[lvar])
    if (config.logchars[lvar++]==ertp) {wrbytes=1;break;}
  if (!wrbytes) return;
  fmt = strcmp(config.language,"RUSSIAN")==0 ? russian[textnum] : english[textnum];

  logtmpstr[0]=ertp;logtmpstr[1]=' ';logtmpstr[2]=0;

  currenttime=time(NULL);
  wrbytes=strftime(logtmpstr+2,80,"%d %b %T DMTC ",localtime(&currenttime));
  strcpy(logfilstr,logtmpstr);
  va_start(args,textnum);
  vsprintf(logtmpstr+2+wrbytes,fmt,args);
  va_end(args);

  for (lvar=0;lvar<strlen(logtmpstr);lvar++)
    if (logtmpstr[lvar]=='\n') insertstr(logtmpstr,logfilstr,lvar+2);

  printf("%s\n",logtmpstr);
  if (logfile!=NULL) fprintf(logfile,"%s\n",logtmpstr);
}

void debug2log(char ertp,pchar fmt,...)
{
  time_t currenttime;
  dword wrbytes,lvar;
  va_list args;

  if (config.debug==NULL) return;

  lvar=strlen(fmt)-1;
  if (fmt[lvar]=='\n') fmt[lvar]=0;

  wrbytes=0;
  lvar=0;
  while (config.debug[lvar])
    if (config.debug[lvar++]==ertp) {wrbytes=1;break;}
  if (!wrbytes) return;

  logtmpstr[0]=ertp;logtmpstr[1]=' ';logtmpstr[2]=0;

  currenttime=time(NULL);
  wrbytes=strftime(logtmpstr+2,80,"DEBUG  %T DMTC ",localtime(&currenttime));
  strcpy(logfilstr,logtmpstr);
  va_start(args,fmt);
  vsprintf(logtmpstr+2+wrbytes,fmt,args);
  va_end(args);

  for (lvar=0;lvar<strlen(logtmpstr);lvar++)
    if (logtmpstr[lvar]=='\n') insertstr(logtmpstr,logfilstr,lvar+2);

  printf("%s\n",logtmpstr);
  if (logfile!=NULL) fprintf(logfile,"%s\n",logtmpstr);
}