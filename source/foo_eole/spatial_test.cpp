#include <cstdio>
#include <vector>
#include <cstdlib>
#include <memory>
#include <algorithm>
#include <ctime>
#include "spatial.h"
typedef std::vector<double> V; static int bad=0;static void ok(bool c,const char*s){printf("%s %s\n",c?"ok  ":"FAIL",s);bad+=!c;} static char t[200];
static double rnd(){return rand()/(double)RAND_MAX*2-1;}
static V music(int n,double side){V x(2*n);double a=0,b=0,c=0;for(int i=0;i<n;i++){a+=.03*(rnd()-a);b+=.03*(rnd()-b);c+=.03*(rnd()-c);double hm=.12*rnd(),hs=.12*rnd();x[2*i]=1.2*(a+side*b)+.3*(hm+side*hs);x[2*i+1]=1.2*(a-side*b)+.3*(hm-side*hs);}return x;}
static double rms(const V&x,int c,size_t from=0){double s=0;size_t n=0;for(size_t i=from;i<x.size()/2;i++){double v=c<2?x[2*i+c]:c==2?(x[2*i]+x[2*i+1])/2:(x[2*i]-x[2*i+1])/2;s+=v*v;n++;}return sqrt(s/n);}
static double db(double a,double b){return 20*log10(a/b);}
static V run(V x,SpatialSettings s,unsigned fs=44100){auto e=std::make_unique<Spatial>();e->take(s);for(size_t i=0;i<x.size();i+=2*512)e->process(&x[i],std::min<size_t>(512,(x.size()-i)/2),fs);return x;}
static double tone(double f,SpatialSettings s,double l,double r,int ch){int n=44100;V x(2*n);for(int i=0;i<n;i++){double v=.1*sin(2*M_PI*f*i/44100);x[2*i]=v*l;x[2*i+1]=v*r;}x=run(x,s);return db(rms(x,ch,n/2),.1/sqrt(2));}
int main(){
 V x=music(88200,.5);ok(run(x,{0,0,1})==x,"off leaves every bit alone");
 {V z(20000);V y=run(z,{1,0,2});double p=0;for(double v:y)p=std::max(p,fabs(v));ok(p<1e-12,"silence stays silent");}
 for(unsigned sp=0;sp<2;sp++)for(unsigned a=0;a<3;a++){V y=run(x,{1,sp,a});double d=db(sqrt(pow(rms(y,0,9000),2)+pow(rms(y,1,9000),2)),sqrt(pow(rms(x,0,9000),2)+pow(rms(x,1,9000),2))),w=0;{V h=x;for(int c=0;c<2;c++){double z=0;for(size_t i=0;i<h.size()/2;i++){z+=.1*(h[2*i+c]-z);h[2*i+c]-=z;}}V g=run(h,{1,sp,a});w=db(rms(g,3,9000)/rms(g,2,9000),rms(h,3,9000)/rms(h,2,9000));}snprintf(t,200,"%s %u: loudness %+.2f dB, sides against middle above the bass %+.2f dB",sp?"speakers  ":"headphones",a,d,w);ok(fabs(d)<.8&&w>.2,t);}
 {double lo=99,hi=-99;for(double f=100;f<14000;f*=1.12){double v=tone(f,{1,0,1},1,1,0);lo=std::min(lo,v);hi=std::max(hi,v);}snprintf(t,200,"a centered voice stays even, headphones: %.1f to %.1f dB",lo,hi);ok(lo>-6&&hi<4,t);}
 {double lo=99,hi=-99;for(double f=100;f<14000;f*=1.12){double v=tone(f,{1,1,2},1,1,2);lo=std::min(lo,v);hi=std::max(hi,v);}snprintf(t,200,"speakers, mono sum only gets a fixed level: %.2f to %.2f dB",lo,hi);ok(hi-lo<.2,t);}
 {double a=tone(6000,{1,0,1},1,0,0),b=tone(6000,{1,0,1},1,0,1);snprintf(t,200,"music on the left stays left: %.1f against %.1f dB",a,b);ok(a-b>6,t);}
 {V z=music(44100,.5);for(double&v:z)v*=6;for(double&v:z)v=v>1?1:v<-1?-1:v;V y=run(z,{1,0,2});double p=0;for(double v:y)p=std::max(p,fabs(v));snprintf(t,200,"full level never passes the limit: %.3f",p);ok(p<=1,t);}
 {auto e=std::make_unique<Spatial>();double prev=0,worst=0,base=0;for(int k=0;k<300;k++){e->take({(unsigned)(k>=50&&k/20%2),(unsigned)(k/7%2),(unsigned)(k/5%3)});V b(2*441);for(int i=0;i<441;i++){double v=.3*sin(2*M_PI*200*(k*441+i)/44100.);b[2*i]=v;b[2*i+1]=v*.4;}e->process(b.data(),441,44100);for(int i=0;i<441;i++){double d=fabs(b[2*i]-prev);(k<50?base:worst)=std::max(k<50?base:worst,d);prev=b[2*i];}}snprintf(t,200,"switching while playing does not click: step %.4f against %.4f",worst,base);ok(worst<base*1.8,t);}
{auto alike=[](SpatialSettings s){V h=music(88200,0);for(int c=0;c<2;c++){double q=0;for(size_t i=0;i<88200;i++){q+=.1*(h[2*i+c]-q);h[2*i+c]-=q;}}V z=run(h,s);double a=0,b=0,c=0;for(size_t i=9000;i<88200;i++){a+=z[2*i]*z[2*i+1];b+=z[2*i]*z[2*i];c+=z[2*i+1]*z[2*i+1];}return a/sqrt(b*c);};double a=alike({1,0,0}),b=alike({1,0,1}),c=alike({1,0,2});snprintf(t,200,"the ears hear a mono song less and less alike: %.3f %.3f %.3f",a,b,c);ok(a<.995&&b<a&&c<b,t);}
 {V z(2*66150);z[0]=1;z[1]=1;V y=run(z,{1,0,2});double p=0;for(size_t i=2*52920;i<y.size();i++)p=std::max(p,fabs(y[i]));snprintf(t,200,"the room is quiet after 1.2 s: %.0f dB",db(p+1e-30,1));ok(p<1e-4,t);}
 for(unsigned fs:{16000u,48000u,96000u,192000u}){V z=music(fs/2,.5);V y=run(z,{1,0,2},fs);double p=0;bool sane=true;for(double v:y){p=std::max(p,fabs(v));sane&=v==v;}snprintf(t,200,"%u Hz: peak %.2f, change %+.1f dB",fs,p,db(rms(y,0),rms(z,0)));ok(sane&&p<=1,t);}
 {V z=music(4000,.5);ok(run(z,{1,0,2},352800)==z,"352800 Hz is passed on untouched");}
 {auto place=[](int c){auto e=std::make_unique<Spatial>();int n=22050;V in(6*n),out(2*n);for(int i=0;i<n;i++)in[6*i+c]=.3*rnd();e->fold(in.data(),out.data(),n,6,0x3F,48000);return db(rms(out,0),rms(out,1));};double fl=place(0),c=place(2),bl=place(4),br=place(5);snprintf(t,200,"5.1: center %.2f, left behind %+.1f, right behind %+.1f dB",c,bl,br);ok(fabs(c)<.01&&bl>3&&br<-3&&fabs(bl+br)<.5&&fl>20,t);}
 {auto e=std::make_unique<Spatial>();int n=4800;V in(8*n),out(2*n);in[0]=1;e->fold(in.data(),out.data(),n,8,0x63F,48000);bool sane=true;for(double v:out)sane&=v==v&&fabs(v)<2;ok(sane,"7.1 is accepted");}
 {V z=music(44100*20,.5);clock_t a=clock();run(z,{1,0,2});double s=(clock()-a)/(double)CLOCKS_PER_SEC;snprintf(t,200,"20 s of music take %.2f s of one processor core (%.1f %%)",s,s*5);ok(s<1.5,t);}
 return bad;}
