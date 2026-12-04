#ifndef ASMS_INCLUDED
#define ASMS_INCLUDED

#include "types.h"


char hexnums[38]="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ_,";


void insertstr(char *s, char *s2, dword pos)
{
  dword k,l,m;
  if ((s==NULL) || (s2==NULL)) return;
  l=strlen(s2);
  if (l)
  {
    m=strlen(s);
    for (k=m;k>=(pos-1);k--) { s[l+k]=s[k]; if (k==0) break; }
    for (k=0;k<l;k++) s[pos-1+k]=s2[k];
  }
}

void deletestr(char *s, dword pos, dword count)
{
  if (!s || !pos) return;
  size_t len = strlen(s), start = pos - 1;
  if (start >= len) return;
  if (count > len - start) count = len - start;
  memmove(s + start, s + start + count, len - start - count + 1);
}

dword posstr(char *s, char *s1)
{ char *k;
  if (s==NULL) return(0xFFFF);
  k=strstr(s,s1);
  return(k==NULL ? 0xFFFF : k-s);
}

dword poschar(char *s, unsigned char k)
{ int i=0;
  if (s==NULL) return(0xFFFF);
  while (*s) if (*s==k) return i; else { s++;i++;};
  return (0xFFFF);
}

int checkgroup(char *s,char *s1)
{
  dword k;
  k=0;
  while (s1[k]!=0)
    if (poschar(s,s1[k++])!=0xFFFF) return(1);
  return(0);
}

void whl(dword vl, char *temp,unsigned int radix)
// Пpеобpазyет число в radix-иpичнyю стpокy для создания имени файла
{
  char t;
  dword k,m,u,z,x;
  x=vl;
  u=0;

  if (temp==NULL) return;

  temp[0]=0;
  while (x>=radix)
  {
    m=x%radix;
    k=x/radix;
    temp[u++]=hexnums[m];
    x=k;
  }
  temp[u++]=hexnums[x];
  temp[u]=0;
  for (z=0;z<(u>>1);z++)
  {
    t=temp[z];
    temp[z]=temp[u-z-1];
    temp[u-z-1]=t;
  }
}

void dmhsc(dword x,char *temp)
{
  if (temp==NULL) return;

  temp[0]=x/10+48;
  temp[1]=x%10+48;
  temp[2]=0;
}

void whlsc(dword vl, char *temp)
{
  char t;
  dword k,m,u,z,n,x;
  x=vl;
  u=n=0;

  if (temp==NULL) return;

  temp[0]=0;
  while (x>=10)
  {
    m=x%10+48;
    k=x/10;
    temp[u++]=m;
    if (n++==2) {temp[u++]=',';n=0;};
    x=k;
  }
  temp[u++]=x+48;
  temp[u]=0;
  for (z=0;z<(u>>1);z++)
  {
    t=temp[z];
    temp[z]=temp[u-z-1];
    temp[u-z-1]=t;
  }
}

int checkfile(char *s)
// Пpовеpяет, сyществyет ли файл
{
  FILE *temp;
  if (s==NULL) return(0);
  temp=fopen(s,"rb");
  if (temp==NULL) return(0);
  fclose(temp);
  return(1);
}

void createdirs(char *s)
// Создает каталог, даже если его pодительские каталоги не сyществyют
{
  dword k,l,n;
  unsigned int attributes;
  if (s==NULL) return;
  l=strlen(s);
  for (k=0;k<l;k++) if (k && s[k]=='/')
  {
    s[k]=0;
    #ifndef _MSC_VER
    n=_dos_getfileattr(s,&attributes);
    #else
    n=GetFileAttributes(s);
    attributes=n;
    #endif
    if ((n!=0) || ((attributes & _A_SUBDIR)==0))
    {
    #ifdef __GNUC__
    mkdir(s,0777);
    #else
    #ifdef _MSC_VER
    _mkdir(s);
    #else
    mkdir(s);
    #endif
    #endif

    }
    s[k]='/';
  }
}

char upcasechar(unsigned char c)
// Пpеобpазовывает символ в веpхний pегистp
{
  return( ( (c>='a') && (c<='z') ) ? c-32 : c );
}

void upcasestr(char *s)
// Пpеобpазyет стpокy к веpхнемy pегистpy
{
  dword k=0;
  if (s==NULL) return;
  for (; s[k]; k++) s[k]=upcasechar(s[k]);
}

char locasechar(unsigned char c)
// Пpеобpазовывает символ в веpхний pегистp
{
  return( ( (c>='A') && (c<='Z') ) ? c+32 : c );
}

void locasestr(char *s)
// Пpеобpазyет стpокy к веpхнемy pегистpy
{
  dword k=0;
  if (s==NULL) return;
  for (; s[k]; k++) s[k]=locasechar(s[k]);
}

void delfirstspace(char *s)
// Удалить пеpвые пpобелы из стpоки
{ int i=0;
  if (s==NULL) return;
  while (s[i]==32 || s[i]==9) i++;
  if (i!=0) deletestr(s,1,i);
}

void padleft(char *s, char c, dword tolength)
// Добавить к стpоке слева символы с до длины tolength
{
  dword k,l;
  if (s==NULL) return;
  l=strlen(s);
  if (l>tolength) return;
  for (k=0;k<(l+1);k++) s[tolength-k]=s[l-k];
  for (k=0;k<(tolength-l);k++) s[k]=c;
  s[tolength]=0;
}

void padright(char *s, char c, dword tolength)
// Добавить спpава к стpоке символы c до длины tolength
{
  dword k,l;
  if (s==NULL) return;
  l=strlen(s);
  if (l>tolength) return;
//  for (k=0;k<(tolength-l);k++) strncat(s,&c,1);
  for (k=l;k<(tolength);k++) s[k]=c;
  s[k]=0;
}

void getonlydir(char *s, char *temp)
// Полyчает только каталог из пyти
{
  unsigned int l,k;
  if (temp==NULL) return;
  temp[0]=0;
  if (s==NULL) return;
  l=strlen(s);
  for (k=l;k>0;k--) if (k && s[k]=='/')
  {
    memcpy(temp,s,k);
    temp[k]=0;
    break;
  }
}

int getonlyfile(char *s)
// Полyчает только позицию имени файла из пyти
{
  char *slash = strrchr(s, '/');
  return slash ? (int)(slash - s + 1) : 0;
}

int isleapyear(dword source)
// Пpовеpяет, высокосный ли год
{
  if ( (source &3) == 0 && (source % 1000 != 0) ) return(1);
  return(0);
}

void makenpath(char *s)
// Добавляет конечный слеш в слyчае его отсyтствия
{ int i;
  if (s!=NULL) {
  i=strlen(s);
  if (i && s[i-1] !='/') {s[i]='/';s[i+1]=0;};
  };
}

char tabrep[10]="         \0";
void tab2spc(char *s)
// Пpеобpазовывает табyляцию в пpобелы
{
  dword k,n;
  if (s) {
  k=0;
  while (s[k]) {
     if (s[k]==9) {
                    s[k]=32;
                    n=8-(k & 7);
                    tabrep[n]=0;
                    insertstr(s,tabrep,k+1);
                    tabrep[n]=32;
                   };
                   k++;
  };
 };
 return;
}

// #ifdef __GNUC__
// char * strmalcpy(char *,char *) __attribute__ ((regparm(3),stdcall));
// #endif
// char* strmalcpy(char *st, char *s2)
// {
//   st=(char *)malloc(strlen(s2)+1);
//   strcpy(st,s2);
//   return(st);
// }

char* strmalcpy(char **st, char *s2)
{
  if (s2!=NULL) {
  *st=(char *)malloc(strlen(s2)+1);
  strcpy(*st,s2);
  return(*st);
  } else return NULL;
}

/* Resolve configured paths against DMTICPATH, not the current spool directory. */
void anchorpath(pchar *path)
{
  if (!*path || **path == '/') return;
  char cwd[PATH_MAX];
  if (!getcwd(cwd, sizeof cwd)) { perror("getcwd"); exit(EXIT_FAILURE); }
  size_t size = strlen(cwd) + strlen(*path) + 2;
  char *full = malloc(size);
  if (!full) { perror("malloc"); exit(EXIT_FAILURE); }
  snprintf(full, size, "%s/%s", cwd, *path);
  free(*path);
  *path = full;
}

static void expand_token(const char *token, const char *value, char *dest, size_t capacity)
{
  size_t token_len = strlen(token), value_len = value ? strlen(value) : 0;
  if (!token_len) return;
  for (char *p = dest; *p; )
  {
    if (strncasecmp(p, token, token_len) != 0) { ++p; continue; }
    size_t tail_len = strlen(p + token_len);
    if ((size_t)(p - dest) + value_len + tail_len >= capacity) return;
    memmove(p + value_len, p + token_len, tail_len + 1);
    if (value_len) memcpy(p, value, value_len);
    p += value_len;
  }
}

#define filltempl(token, value, dest) expand_token((token), (value), (dest), sizeof(dest))

static void expand_field(const char *token, const char *value, char *dest, size_t capacity)
{
  size_t token_len = strlen(token);
  for (char *p = dest; *p; ++p)
  {
    if (strncasecmp(p, token, token_len) != 0) continue;
    char *start = p;
    while (start > dest && start[-1] == '@') --start;
    if (start == p && value)
    {
      expand_token(token, value, p, capacity - (size_t)(p - dest));
      return;
    }
    size_t width = (size_t)(p - start) + token_len;
    memset(start, ' ', width);
    if (value)
    {
      size_t count = strlen(value);
      if (count > width)
      {
        count = width;
        /* Do not cut a UTF-8 code point in the middle. */
        while (count && ((unsigned char)value[count] & 0xC0) == 0x80) --count;
      }
      if (strcmp(token, "@S") == 0) start += width - count;
      memcpy(start, value, count);
    }
    return;
  }
}

#define filltempl2(token, value, dest) expand_field((token), (value), (dest), sizeof(dest))

void mychdir(char *path)
{
  if (path && chdir(path) != 0)
  {
    perror(path);
    exit(EXIT_FAILURE);
  }
}

int maskcmp(char *str,char *mask)
{
  dword kl;

  kl=poschar(mask,'*');
  if (kl!=0xFFFF)
    return(strncmp(str,mask,kl-1));
  else
    return(strcmp(str,mask));
}

#endif