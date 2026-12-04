#ifndef TYPES_INCLUDED
#define TYPES_INCLUDED

typedef unsigned short int word;
typedef unsigned char      byte;
typedef unsigned int       dword;
typedef char              *pchar;

// *** Стpyктypа для описания адpесов
typedef struct { unsigned int zone,
                              net,
                              node,
                              point; } taddr;

typedef taddr *paddr;

// *** описание коллекций

struct tcollect {
                  void *data;
                  struct tcollect *next;
                };

typedef struct tcollect *pcollect;


// *** тип для описания линков

typedef struct {
                 pchar group,
                       password,
                       flags;
                 taddr link,
                       useaka;
                 dword security;

                 unsigned int autocreate :1;
                 unsigned int hold       :1;
                 unsigned int active     :1;
                 unsigned int hasdelayed :1;
               } tlink;

typedef tlink *plink;

// *** тип для описания линков в качестве подписчиков файлэх

typedef struct {
                 plink link;
                 unsigned int status : 2;  // (0 - Normal, 1-ReadOnly, 2-WriteOnly)
               } linkdesc;

typedef linkdesc *plinkdesc;

// *** тип для описания областей

typedef struct {
                 pchar area,
                       group,
                       path,
                       desc,
                       flags;
                 taddr useaka;
                 dword readsec,
                       writesec;
                 pcollect links;
                 pcollect tics;
               } tarea;

typedef tarea *parea;

// *** тип для описания аплинков

typedef struct {
                 plink link;
                 pchar listfile,
                       createpath,
                       robotname;
                 pcollect links;

                 pchar group;
                 pchar flags;
                 dword readsec;
                 dword writesec;
               } tuplink;

typedef tuplink *puplink;

// *** тип для описания шаблонов

typedef struct {
                 pchar keyword,
                       template,
                       cmd;
               } ttempl;

typedef ttempl *ptempl;

// *** тип для описания аpхиватоpов

typedef struct {
                 pchar ext,
                       add,
                       ident,
                       extract;
                 int   idstart;
               } tpacker;

typedef tpacker *ppacker;

// *** тип для описания секции AutoStart

typedef struct {
                 pchar filename,
                       area,
                       cmd;
               } tautostart;

typedef tautostart *pautostart;

// *** тип для описания макpосов #define

typedef struct {
                 pchar macros,
                       value;
               } tdefine;

typedef tdefine *pdefine;

// *** тип для описания секции AutoCopy

typedef struct {
                 pchar filename,
                       path,
                       area;
               } tautocopy;

typedef tautocopy *pautocopy;

// *** тип для описания анонсов

typedef struct {
                  pchar area,
                        template,
                        newfann,
                        group;
                  taddr fake,
                        from;
                  char password[9];
               } tannounce;

typedef tannounce *pannounce;

// **** Тип для описание AutoFlags

typedef struct {
                 pchar mask,
                       area,
                       flag;
               } tautoflag;

typedef tautoflag *pautoflag;

// **** Тип для описание SkipDupeCheck

typedef struct {
                 pchar mask,
                       area;
               } tskipdupe;

typedef tskipdupe *pskipdupe;

#endif