/* renders guitar.c to float stereo on stdout from "time_ms string note vel mute" / "damp" / "p" lines */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#ifndef PLAT_HOST
#define PLAT_HOST
#endif
#include "guitar.h"
int main(int c, char **v){ static struct{double t;char k;float a[5];} e[20000]; int n=0,i=0; char b[200]; double end=atof(v[1]);
 while(fgets(b,200,stdin)&&n<20000){char k; float a[5]={0}; double t; if(sscanf(b,"%lf %c %f %f %f %f %f",&t,&k,a,a+1,a+2,a+3,a+4)<2)continue; e[n].t=t;e[n].k=k;memcpy(e[n].a,a,sizeof a);n++;}
 gt_reset(); float l[32],r[32],o[64];
 for(double t=0;t<end;t+=32/44.1){ for(;i<n&&e[i].t<=t;i++){float*a=e[i].a; if(e[i].k=='n')gt_pluck(a[0],a[1],a[2],0,a[3]); else if(e[i].k=='d')gt_damp(a[0],a[1]); else if(e[i].k=='b')gt_bend(a[0],a[1]); else {gt_p.type=a[0];gt_p.pluck=a[1];gt_p.tone=a[2];gt_p.sustain=a[3];gt_p.room=a[4];}}
  gt_tick(l,r); for(int k=0;k<32;k++){o[2*k]=l[k];o[2*k+1]=r[k];} fwrite(o,4,64,stdout);} }
