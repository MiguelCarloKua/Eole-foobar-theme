// Pictures of the cover flow and the flip, without foobar2000: node cards.js folder
const fs=require('fs'),{execFileSync}=require('child_process'),dir=process.argv[2];global.window={};
global.gdi={CreateImageFromPixelData:(p,w,h)=>({p,w,h})};
eval(fs.readFileSync(__dirname+'/../../themes/eole/js/JSvisuals.js','utf8')+';global.EV=EoleVisuals');
const v=new EV(fs.readFileSync(__dirname+'/../../themes/eole/js/JSvisuals.wasm'));
const save=(n,i)=>{const o=Buffer.from(i.p);for(let k=0;k<o.length;k+=4){const b=o[k];o[k]=o[k+2];o[k+2]=b}fs.writeFileSync(dir+'/x.rgba',o);execFileSync('convert',['-size',i.w+'x'+i.h,'-depth','8','rgba:'+dir+'/x.rgba',dir+'/'+n+'.png'])};
const S=480,tex=[];for(let n=0;n<11;n++){execFileSync('convert',['-size','480x480','plasma:tomato'+'-steelblue','-seed',''+n,'-modulate','100,120,'+(n*18),'-gravity','center','-pointsize','200','-fill','white','-annotate','0',''+n,'-depth','8','bgra:'+dir+'/t.raw']);tex.push(v.keep('c'+n,v.turned(fs.readFileSync(dir+'/t.raw'),S,0xFFFFFF)))}
execFileSync('convert',['-size','560x640','xc:white','-fill','steelblue','-draw','rectangle 0,0 560,90','-fill','black','-pointsize','30','-annotate','+20+140','1  First song                3:20','-annotate','+20+190','2  Second song            4:05','-depth','8','bgra:'+dir+'/t.raw']);
const back=v.keepTurned('back',fs.readFileSync(dir+'/t.raw'),560,640,0xFFFFFF);
eval(fs.readFileSync(__dirname+'/../../themes/eole/js/JSvisuals.js','utf8').match(/function EoleFlow[\s\S]*?\n}\n/)[0]+';global.EF=EoleFlow');
const W=1240,H=760;let ms=0,n=0;
const shot=(name,at,t)=>{const a=performance.now();EF(v,{w:W,h:H,back:0xFFFFFF,size:440,cy:290,at,count:11,tex:i=>[tex[i],S],flip:t,panel:[back,560,640,320]});ms+=performance.now()-a;n++;if(name)save(name,v.copy())};
for(let k=0;k<100;k++)shot('',3+k/30,0);console.log('mean',(ms/n).toFixed(2));
shot('f1',5,0);shot('f2',5.35,0);shot('f3',5,0.3);shot('f4',5,0.45);shot('f5',5,0.62);shot('f6',5,0.85);
