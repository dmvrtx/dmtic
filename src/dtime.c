// Работа с UnixDate

struct datetype {
       dword day, month, year, dow;
       };

dword const D0=1461;
dword const D1=146097;
dword const D2=1721119;
int dayspermonth[]={31,28,31,30,31,30,31,31,30,31,30,31};
int const daysperyear[]={31,59,90,120,151,181,212,243,273,304,334,365};
int const daysperleapyear[]={31,60,91,121,152,182,213,244,274,305,335,366};
dword const secsperyear=31536000;
dword const secsperleapyear=31622400;
dword const secsperday=86400;
dword const secsperhour=3600;
byte const secsperminute=60;

dword norm2unix(dword y,dword m,dword d,
                        dword h,dword min,dword s)
{
  dword unixdate, index;
  unixdate=s+(min*secsperminute)+(secsperhour*h)-((dword)config.utc*secsperhour);
  if (d>1) unixdate+=secsperday*(d-1);
  if (isleapyear) dayspermonth[1]=29; else dayspermonth[1]=28;
  index=1;
  if (m>1) for (index=0; index<(m-1); index++) unixdate+=secsperday*dayspermonth[index];
  while (y>1970) if (isleapyear(y--)) unixdate+=secsperleapyear; else unixdate+=secsperyear;
  return(unixdate);
}