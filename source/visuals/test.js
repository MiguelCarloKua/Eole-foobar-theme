// Draws every backdrop and the cards without foobar2000, for looks and speed: node test.js folder
const fs=require('fs'),{execFileSync}=require('child_process'),dir=process.argv[2];global.window={};
global.gdi={CreateImageFromPixelData:(p,w,h)=>({p,w,h})};
eval(fs.readFileSync(__dirname+'/../../themes/eole/js/JSvisuals.js','utf8')+';global.EV=EoleVisuals');
const v=new EV(fs.readFileSync(__dirname+'/../../themes/eole/js/JSvisuals.wasm'));
const save=(n,i)=>{const o=Buffer.from(i.p);for(let k=0;k<o.length;k+=4){const b=o[k];o[k]=o[k+2];o[k+2]=b}fs.writeFileSync(dir+'/x.rgba',o);execFileSync('convert',['-size',i.w+'x'+i.h,'-depth','8','rgba:'+dir+'/x.rgba',dir+'/'+n+'.png'])};
const W=1320,H=930;let now=1e6;
for(const kind of ['leds','wave','wmpbars','scope','alchemy','battery','milk','bars']){let t=0,i;for(let f=0;f<90;f++){now+=20;const levels=Float32Array.from({length:72},(_,k)=>Math.max(0,Math.min(1,(0.85-k/100)*(0.6+0.4*Math.sin(now/300+k*0.4)))));const pcm=Float32Array.from({length:2600},(_,k)=>0.5*Math.sin(k/90+now/50)*Math.sin(k/400)+0.1*Math.sin(k/9));const a=performance.now();i=v.frame({kind,w:W,h:H,back:0x10140a,levels,pcm,words:false,unit:1,now});if(f>9)t+=performance.now()-a}console.log(kind,(t/80).toFixed(2),'ms');save(kind,i)}
