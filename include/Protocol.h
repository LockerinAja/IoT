#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
namespace Protocol {
// BE emits uppercase CommandType; retain exact lowercase legacy aliases.
// Return the canonical internal spelling, or empty for unknown commands.
inline const char* command(const char* value) {
  if(!value) return "";
  const char* upper[]={"UNLOCK","DEACTIVATE","ACTIVATE","MAINTENANCE_ON","MAINTENANCE_OFF","COOLER_OFF","RESET"};
  const char* lower[]={"unlock","deactivate","activate","maintenance_on","maintenance_off","cooler_off","reset"};
  for(size_t i=0;i<7;++i)
    if(strcmp(value,upper[i])==0 || strcmp(value,lower[i])==0) return lower[i];
  return "";
}
inline bool hex(const char* s, size_t n) {
  if(!s || strlen(s)!=n) return false;
  for(size_t i=0;i<n;++i) if(!((s[i]>='0'&&s[i]<='9')||(s[i]>='a'&&s[i]<='f'))) return false;
  return true;
}
// Parse UTC with optional 1..9 fractional digits. Reject normalized invalid dates.
inline int64_t utc(const char* s) {
  if(!s) return 0;
  size_t n=strlen(s); if(n<20 || n>30 || s[4]!='-' || s[7]!='-' || s[10]!='T' || s[13]!=':' || s[16]!=':' || s[n-1]!='Z') return 0;
  int vals[6]={}; const int starts[]={0,5,8,11,14,17}, widths[]={4,2,2,2,2,2};
  for(int j=0;j<6;++j) for(int k=0;k<widths[j];++k) {char c=s[starts[j]+k]; if(c<'0'||c>'9') return 0; vals[j]=vals[j]*10+c-'0';}
  if(n>20) {if(s[19]!='.' || n<22) return 0; for(size_t i=20;i<n-1;++i) if(s[i]<'0'||s[i]>'9') return 0;}
  int y=vals[0],m=vals[1],d=vals[2]; const int md[]={31,28,31,30,31,30,31,31,30,31,30,31};
  bool leap=y%4==0 && (y%100!=0||y%400==0);
  if(y<2020||y>2099||m<1||m>12||d<1||d>md[m-1]+(m==2&&leap)||vals[3]>23||vals[4]>59||vals[5]>59) return 0;
  int64_t days=0; for(int a=1970;a<y;++a) days+=365+(a%4==0&&(a%100!=0||a%400==0));
  for(int a=1;a<m;++a) days+=md[a-1]+(a==2&&leap);
  return ((days+d-1)*24+vals[3])*3600+vals[4]*60+vals[5];
}
inline bool newer(int64_t incoming, int64_t applied) {return incoming>0 && incoming>=applied;}
}
