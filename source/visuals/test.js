// Draws every backdrop and the cards without foobar2000, for looks and speed: node test.js folder
const fs=require('fs'),{execFileSync}=require('child_process'),dir=process.argv[2];global.window={};
global.gdi={CreateImageFromPixelData:(p,w,h)=>({p,w,h})};
eval(fs.readFileSync(__dirname+'/../../themes/eole/js/JSvisuals.js','utf8')+';global.EV=EoleVisuals;global.EL=EoleLooks');
const v=new EV(fs.readFileSync(__dirname+'/../../themes/eole/js/JSvisuals.wasm'));
const save=(n,i)=>{const o=Buffer.from(i.p);for(let k=0;k<o.length;k+=4){const b=o[k];o[k]=o[k+2];o[k+2]=b}fs.writeFileSync(dir+'/x.rgba',o);execFileSync('convert',['-size',i.w+'x'+i.h,'-depth','8','rgba:'+dir+'/x.rgba',dir+'/'+n+'.png'])};
const W=1320,H=930;let now=1e6;
const only=process.argv[3],kinds=only=='psp'?[['wings',-1],['burst',-1],['tape',-1]]:only?[[only,+process.argv[4]||-1]]:[['leds',-1],['water',-1],['clouds',-1],['lines',-1],['blocks',-1],['lime',-1],['amber',-1],['xmb',-1],['threads',-1],['lights',-1],['wave',-1],['wmpbars',-1],['scope',-1],['bars',-1],...['battery','alchemy','milk'].flatMap(k=>EL[k].map((_,n)=>[k,n]))];
for(const [kind,look] of kinds){let t=0,i;for(let f=0;f<90;f++){now+=20;const levels=Float32Array.from({length:72},(_,k)=>Math.max(0,Math.min(1,(0.85-k/100)*(0.6+0.4*Math.sin(now/300+k*0.4)))));const pcm=Float32Array.from({length:2600},(_,k)=>0.5*Math.sin(k/90+now/50)*Math.sin(k/400)+0.1*Math.sin(k/9));const a=performance.now();i=v.frame({kind,look,w:W,h:H,back:kind=='blocks'?0xF6F1F3:/^(xmb|threads|lights|wave)$/.test(kind)?0x1c4f8f:0x10140a,levels,pcm,words:process.argv[4]=='words',unit:1,now,progress:.35,minutes:4});if(f>9)t+=performance.now()-a}const n=kind+(look<0?'':look);console.log(n.padEnd(12),(t/80).toFixed(2),'ms',look<0?'':EL[kind][look][5]);save(n,i)}
