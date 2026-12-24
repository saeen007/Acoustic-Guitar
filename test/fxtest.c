/* measures fx.c alone: prints levels and times; build as in fxtest line of README's tests */
#include <stdio.h>
#include <math.h>
#include <time.h>
#ifndef PLAT_HOST
#define PLAT_HOST
#endif
#include "guitar.h"
#include "fx.h"
static float L[44100*12], R[44100*12];
static void go(int c,int e,int h,int q,int kind,double f,int bpm){ uint8_t a[4]={c,e,h,q}; fx_reset(); float z[32],y[32]; for(int i=0;i<3000;i++){for(int k=0;k<32;k++)z[k]=y[k]=0; fx_tick(z,y,a,bpm);} 
 for(int i=0;i+32<=44100*12;i+=32){ float l[32],r[32]; for(int k=0;k<32;k++){int t=i+k; l[k]=r[k]= kind==0?(t<200?sinf(t*.3f)*.5f:0):.25*sin(2*M_PI*f*t/44100);} fx_tick(l,r,a,bpm); for(int k=0;k<32;k++){L[i+k]=l[k];R[i+k]=r[k];} } }
static double rms(float*x,double a,double b){double s=0;int n=0;for(int i=a*44100;i<b*44100;i++,n++)s+=x[i]*x[i];return 20*log10(sqrt(s/n)+1e-12);}
int main(void){ double ref; go(0,0,0,50,1,440,96); ref=rms(L,1,3); printf("all off changes the level by %.3f dB\n",ref-20*log10(.25/sqrt(2)));
 int q[]={0,25,75,100}; double f[]={100,300,700,2000,6000}; for(int i=0;i<4;i++){printf("EQ %3d:",q[i]);for(int j=0;j<5;j++){go(0,0,0,q[i],1,f[j],96);printf(" %gHz %+.1f",f[j],rms(L,1,3)-ref);}puts("");}
 int b[]={40,96,120,220}; for(int i=0;i<4;i++){go(0,60,0,50,0,0,b[i]); printf("echo at %d BPM (dotted eighth %.0f ms):",b[i],45000./b[i]); double p=0; int t=8000; for(int n=0;n<4;n++){int at=0;p=0;double w=45.0/b[i]*44100; while(w>32752)w/=2; int c=(int)(w*(n+1)); for(int k=c-600;k<c+900&&k<44100*12;k++)if(fabsf(L[k])>p){p=fabsf(L[k]);at=k;} printf(" %.0fms %.1fdB",at/44.1,20*log10(p/.5+1e-9));} (void)t; puts("");}
 int h[]={20,50,100}; for(int i=0;i<3;i++){go(0,0,h[i],50,0,0,96); double a=rms(L,.5,.7),c=rms(L,1.5,1.7); printf("hall %d: %.1f dB at 0.5 s, T60 %.1f s, left/right %.1f\n",h[i],a,60/(a-c),rms(L,.5,.7)-rms(R,.5,.7));}
 go(100,100,100,100,1,392,96); float m=0; for(int i=0;i<44100*12;i++)if(fabsf(L[i])>m)m=fabsf(L[i]); printf("everything full, steady tone: peak %.2f from 0.25\n",m);
 uint8_t c[5][4]={{0,0,0,50},{50,0,0,50},{0,50,0,50},{0,0,50,50},{0,0,0,80}}; const char*n[]={"off","chorus","echo","hall","eq"}; float l[32],r[32]; 
 double g; { gt_reset(); for(int s=0;s<6;s++)gt_pluck(s,GT_OPEN[s]+2,110,0,0); clock_t t=clock(); for(int i=0;i<40000;i++)gt_tick(l,r); g=clock()-t; }
 for(int i=0;i<5;i++){fx_reset(); clock_t t=clock(); for(int k=0;k<40000;k++){for(int j=0;j<32;j++)l[j]=r[j]=.1f*(j&3); fx_tick(l,r,c[i],96);} printf("%s: %.0f%% of the guitar's own work\n",n[i],100.*(clock()-t)/g);} }
