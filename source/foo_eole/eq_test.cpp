#include <cstdio>
#include <vector>
#include <cstdlib>
#include "equalizer.h"
static int bad=0;static void ok(bool c,const char*s){printf("%s %s\n",c?"ok  ":"FAIL",s);bad+=!c;}
static double level(EqSettings s,double f,int ch,int fs=44100){Equalizer e;e.take(s);int n=fs;std::vector<double>x(2*n);for(int i=0;i<n;i++)x[2*i]=x[2*i+1]=.05*sin(2*M_PI*f*i/fs);e.process(x.data(),n,2,fs);double p=0;for(int i=n/2;i<n;i++)p=std::max(p,fabs(x[2*i+ch]));return 20*log10(p/.05);}
int main(){char t[160];auto near=[](double a,double b,double d=.15){return fabs(a-b)<d;};
 EqSettings s={0,1,{{0,1000,6,1.4f,0}}};double v=level(s,1000,0);snprintf(t,160,"peak +6 dB at 1 kHz: %.2f",v);ok(near(v,6),t);ok(near(level(s,40,0),0),"and nothing at 40 Hz");
 s.band[0]={1,200,8,.707f,0};v=level(s,25,0);snprintf(t,160,"low shelf +8: %.2f at 25 Hz",v);ok(near(v,8,.3)&&near(level(s,200,0),4,.2)&&near(level(s,8000,0),0),t);
 s.band[0]={2,4000,-5,.707f,0};ok(near(level(s,16000,0),-5,.3)&&near(level(s,100,0),0),"high shelf -5");
 s.band[0]={3,1000,0,.707f,0};ok(near(level(s,1000,0),-3,.1)&&level(s,8000,0)<-34,"low pass 12 dB per octave");
 s.band[0]={4,1000,0,.707f,0};ok(near(level(s,1000,0),-3,.1)&&level(s,125,0)<-34,"high pass");
 s.band[0]={5,1000,0,4,0};ok(level(s,1000,0)<-30&&near(level(s,100,0),0),"notch");
 s.band[0]={0,1000,6,1.4f,1};ok(near(level(s,1000,0),6)&&near(level(s,1000,1),0),"left side only");
 s={-6,0,{}};ok(near(level(s,500,1),-6),"preamp -6");
 {Equalizer e;EqSettings z={0,0,{}};e.take(z);std::vector<double>x(2000),y;for(auto&q:x)q=.5*(rand()/(double)RAND_MAX-.5);y=x;e.process(x.data(),1000,2,44100);ok(x==y,"flat leaves the music bit for bit alone");}
 {Equalizer e;EqSettings a={0,6,{{0,60,0,1,0},{0,150,0,1,0},{0,400,0,1,0},{0,1000,0,1,0},{0,2400,0,1,0},{0,15000,0,1,0}}};double prev=0,worst=0,base=0;for(int k=0;k<200;k++){a.band[3].gain=(k%2)?12:-12;if(k>20)e.take(a);std::vector<double>x(2*441);for(int i=0;i<441;i++)x[2*i]=x[2*i+1]=.2*sin(2*M_PI*300*(k*441+i)/44100.);e.process(x.data(),441,2,44100);for(int i=0;i<441;i++){double d=fabs(x[2*i]-prev);(k>20?worst:base)=std::max(k>20?worst:base,d);prev=x[2*i];}}snprintf(t,160,"no clicks while a band is dragged: step %.4f against %.4f",worst,base);ok(worst<base*2.2,t);}
 {EqSettings l={12,3,{{1,100,15,.7f,0},{0,1000,15,1,0},{2,5000,15,.7f,0}}};Equalizer e;e.take(l);std::vector<double>x(88200);for(int i=0;i<44100;i++)x[2*i]=x[2*i+1]=.9*sin(2*M_PI*100*i/44100.);e.process(x.data(),44100,2,44100);double p=0;for(double q:x)p=std::max(p,fabs(q));snprintf(t,160,"extreme settings stay below the limit: %.3f",p);ok(p<=1,t);}
 for(int fs:{8000,48000,96000,192000}){EqSettings q={0,2,{{0,60,5,1,0},{2,15000,5,.7f,0}}};double r=level(q,60,0,fs);snprintf(t,160,"%d Hz: %.2f",fs,r);ok(near(r,5,.3),t);}
 return bad;}
