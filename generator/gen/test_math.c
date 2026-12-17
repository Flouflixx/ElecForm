#include <stdint.h>
#include <stdio.h>
#include <math.h>
#define SQRT(v) __builtin_sqrtf(v)
#include "mathf.c"
static double worst[10]; static const char *nm[]={"exp","log","log10","pow10","sin","cos","atan","asin","acos","tan"};
static void upd(int k,double got,double want,double abs_floor){ double e=fabs(got-want)/(fabs(want)+abs_floor); if(e>worst[k])worst[k]=e; }
int main(void){
  for(float x=-80;x<=85;x+=0.0137f) upd(0,m_exp(x),exp((double)x),0);
  for(float x=1e-6f;x<1e6;x*=1.0007f) upd(1,m_log(x),log((double)x),1e-9);
  for(float x=1e-6f;x<1e6;x*=1.0011f) upd(2,m_log10(x),log10((double)x),1e-9);
  for(float x=-10;x<=10;x+=0.0113f) upd(3,m_pow10(x),pow(10.0,(double)x),0);
  const double D=M_PI/180;
  for(float d=-1000;d<=1000;d+=0.0731f){ upd(4,m_sind(d),sin(d*D),1e-3); upd(5,m_cosd(d),cos(d*D),1e-3);}
  for(float x=-1000;x<=1000;x+=0.00731f*(1+fabsf(x))) upd(6,m_atand(x),atan((double)x)/D,1e-3);
  for(float s=-1;s<=1;s+=0.00043f){ upd(7,m_asind(s),asin((double)s)/D,1e-3); upd(8,m_acosd(s),acos((double)s)/D,1e-3);}
  for(float d=-85.0f;d<=85.0f;d+=0.0517f) upd(9,m_tand(d),tan(d*D),1e-3);
  int bad=0; for(int k=0;k<10;k++){ printf("%-6s worst err %.3g\n",nm[k],worst[k]); if(worst[k]>3e-6) bad=1; }
  printf("sind(180)=%g cosd(90)=%g cosd(60)=%g acosd(.5)=%g atand(1)=%g\n",m_sind(180),m_cosd(90),m_cosd(60),m_acosd(.5f),m_atand(1));
  return bad;}
