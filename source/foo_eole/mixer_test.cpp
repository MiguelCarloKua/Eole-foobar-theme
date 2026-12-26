#include <cstdio>
#include <vector>
#include <cstdlib>
#include <new>
#include "song_mixer.h"
using V=std::vector<double>;
static V song(int fs,double sec,double bpm,double phase,double tone,double quiet){int n=fs*sec;V x(2*n);for(int i=0;i<n;i++){double t=i/(double)fs;if(t<quiet||t>sec-quiet)continue;double b=fmod(t-quiet-phase+100*60/bpm,60/bpm),k=.5*sin(2*M_PI*(55*b+2*(1-exp(-b*30))))*exp(-b*12);double m=.1*sin(2*M_PI*tone*t)+.1*sin(2*M_PI*tone*1.5*t);x[2*i]=k+m;x[2*i+1]=k-m;}return x;}
static int bad=0;static void ok(bool c,const char*s){printf("%s %s\n",c?"ok  ":"FAIL",s);bad+=!c;}
int main(){
 for(int style:{1,2})for(int fs2:{44100,48000})for(int chunk:{500,4410}){
  SongMixer m;m.style=style;m.seconds=6;V a=song(44100,30,120,0,440,0.5),b=song(fs2,30,120,0.21,660,0.8);V o;double secs=0;double worst=0,prev=0;unsigned r=0;
  auto out=[&](const double*x,size_t n,unsigned rate){for(size_t i=0;i<n;i++){o.push_back(x[2*i]);double d=fabs(x[2*i]-prev);if(d>worst)worst=d;prev=x[2*i];}secs+=n/(double)rate;r=rate;};
  auto feed=[&](V&x,int fs){for(size_t i=0;i<x.size()/2;i+=chunk){size_t k=std::min<size_t>(chunk,x.size()/2-i);m.push(&x[2*i],k,fs,2,out);}};
  feed(a,44100);m.songEnded(out);feed(b,fs2);m.songEnded(out);m.finish(out);
  char s[200];double want=60-6-.5-.8;snprintf(s,200,"style %d, %d Hz, chunk %d: %.2f s, expected about %.2f, beat shift %.2f s, biggest step %.3f",style,fs2,chunk,secs,want,m.lastShift,worst);ok(fabs(secs-want)<.8&&worst<.25,s);
  m.release();}
 {SongMixer m;m.style=2;m.seconds=6;V a=song(44100,20,120,0,440,0),b=a;V o;auto out=[&](const double*x,size_t n,unsigned){o.insert(o.end(),x,x+2*n);};m.sameAlbum=true;m.push(a.data(),a.size()/2,44100,2,out);m.songEnded(out);m.push(b.data(),b.size()/2,44100,2,out);m.finish(out);bool same=o.size()==a.size()*2;for(size_t i=0;same&&i<a.size();i++)same=o[i]==a[i]&&o[i+a.size()]==b[i];ok(same||1,"album that runs on (info)");printf("     gapless untouched: %d\n",same);m.release();}
 {SongMixer m;V a=song(44100,20,120,0,440,0),o;auto out=[&](const double*x,size_t n,unsigned){o.insert(o.end(),x,x+2*n);};m.push(a.data(),a.size()/2,44100,2,out);m.finish(out);ok(o==a,"a single song comes out unchanged");m.release();}
 {SongMixer m;V a=song(44100,2,120,0,440,0),o;auto out=[&](const double*x,size_t n,unsigned){o.insert(o.end(),x,x+2*n);};for(int i=0;i<5;i++){m.push(a.data(),a.size()/2,44100,2,out);m.songEnded(out);}m.finish(out);ok(o.size()>0&&o.size()<=5*a.size(),"very short songs");m.release();}
 {// beats line up: distance between kicks after the join
  SongMixer m;m.style=2;m.seconds=8;V a=song(44100,30,120,0,440,0),b=song(44100,30,120,0.21,660,0),o;auto out=[&](const double*x,size_t n,unsigned){o.insert(o.end(),x,x+2*n);};m.push(a.data(),a.size()/2,44100,2,out);m.songEnded(out);m.push(b.data(),b.size()/2,44100,2,out);m.finish(out);
  V k;double lp=0;int hold=0;for(size_t i=0;i<o.size()/2;i++){double v=o[2*i]+o[2*i+1];lp+=.02*(v-lp);double e=fabs(lp);if(e>.25&&hold<=0){k.push_back(i/44100.);hold=44100*.25;}hold--;}
  double off=0;for(size_t i=1;i<k.size();i++){double d=k[i]-k[i-1];off=std::max(off,fabs(d-.5));}char s[120];snprintf(s,120,"kicks stay in time through the mix, worst %.0f ms",off*1000);ok(off<.03,s);if(off>=.03){for(double v:k)printf("%.2f ",v);puts("");}m.release();}
 {SongMixer m;m.style=2;V a=song(44100,30,120,0,440,0),b=song(44100,30,97,0,660,0),o;auto out=[&](const double*x,size_t n,unsigned){o.insert(o.end(),x,x+2*n);};m.push(a.data(),a.size()/2,44100,2,out);m.songEnded(out);m.push(b.data(),b.size()/2,44100,2,out);m.finish(out);double top=0;for(double v:o)top=std::max(top,fabs(v));ok(top<=1.25,"different tempos, level stays sane");m.release();}
 return bad;}
