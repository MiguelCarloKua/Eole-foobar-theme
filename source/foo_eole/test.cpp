#include <cstdio>
#include <vector>
#include <cstdlib>
#include <cmath>
#include <chrono>
#include "center_remover.h"
using V=std::vector<double>;
static V run(CenterRemover&c,const V&x,int chunk){V o;std::vector<double>b(2*(chunk+65536));size_t n=x.size()/2;for(size_t i=0;i<n;i+=chunk){int k=std::min<size_t>(chunk,n-i);int m=c.process(&x[2*i],k,b.data());o.insert(o.end(),b.begin(),b.begin()+2*m);}int m=c.drain(b.data());o.insert(o.end(),b.begin(),b.begin()+2*m);return o;}
static double db(const V&a){double s=0;for(double v:a)s+=v*v;return 10*log10(s/a.size()+1e-20);}
static double rnd(){return rand()/(double)RAND_MAX*2-1;}
int main(){int fs=44100,n=fs*8;std::vector<double>mem(CenterRemover::doubles());CenterRemover c;c.mem=mem.data();
 auto zero=V(2*n);V voc=zero,inst=zero,bass=zero;double p[8]={0},lp=0,wl=0,wr=0;
 for(int i=0;i<n;i++){double t=i/(double)fs,f=220*(1+.25*floor(fmod(t*2,4)))*(1+.006*sin(2*M_PI*5.5*t)),env=pow(sin(M_PI*fmod(t*2,1)),.5);p[0]+=2*M_PI*f/fs;double v=0;for(int h=1;h<24;h++)v+=sin(h*p[0])/h*exp(-pow((h*f-900)/1500,2));v+=.02*rnd();v*=.35*env;voc[2*i]=voc[2*i+1]=v;
  double g=0,k=0;for(int h=1;h<9;h++){g+=sin(2*M_PI*196*h*t+h)/h;k+=sin(2*M_PI*293.7*h*t)/h;}wl=.98*wl+.02*rnd();wr=.98*wr+.02*rnd();inst[2*i]=.16*g+.05*k+.6*wl;inst[2*i+1]=.04*g+.17*k+.6*wr;
  double b=.3*sin(2*M_PI*70*t);bass[2*i]=bass[2*i+1]=b;}
 V mix=zero;for(int i=0;i<2*n;i++)mix[i]=voc[i]+inst[i]+bass[i];
 for(int chunk:{512,1000,44100}){c.setup(fs);auto o=run(c,mix,chunk);printf("chunk %d in %zu out %zu\n",chunk,mix.size()/2,o.size()/2);}
 c.setup(fs);auto t0=std::chrono::steady_clock::now();V o=run(c,mix,1024);double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
 V base=zero;for(int i=0;i<2*n;i++)base[i]=inst[i]+bass[i];
 // projection of the output on the vocal and on the backing
 auto dot=[&](const V&a,const V&b){double s=0;for(size_t i=0;i<a.size();i++)s+=a[i]*b[i];return s;};
 printf("vocal left %.1f dB, bass kept %.2f dB, instruments kept %.2f dB, speed %.0fx realtime\n",20*log10(fabs(dot(o,voc)/dot(voc,voc))),20*log10(fabs(dot(o,bass)/dot(bass,bass))),20*log10(fabs(dot(o,inst)/dot(inst,inst))),8000/ms);
 V e=zero;for(int i=0;i<2*n;i++)e[i]=o[i]-base[i];printf("vocal/backing before %.1f dB, error/backing after %.1f dB\n",db(voc)-db(base),db(e)-db(base));
 V old=zero;for(int i=0;i<n;i++){double s=(mix[2*i]-mix[2*i+1])/2;old[2*i]=s;old[2*i+1]=-s;}printf("plain L-R: bass %.1f dB instruments %.1f dB\n",20*log10(fabs(dot(old,bass)/dot(bass,bass))+1e-9),20*log10(fabs(dot(old,inst)/dot(inst,inst))));
 V mono=zero;for(int i=0;i<2*n;i++)mono[i]=voc[i]+bass[i];c.setup(fs);auto m=run(c,mono,777);double d=0;for(int i=0;i<2*n;i++)d=fmax(d,fabs(m[i]-mono[i]));printf("mono untouched, max error %.1e\n",d);
 V side=zero;for(int i=0;i<n;i++){side[2*i]=inst[2*i];}c.setup(fs);auto q=run(c,side,777);d=0;for(int i=0;i<2*n;i++)d=fmax(d,fabs(q[i]-side[i]));printf("left-only untouched, max error %.1e\n",d);
 c.setup(96000);auto h=run(c,mix,5000);printf("96k len ok %d\n",h.size()==mix.size());}
