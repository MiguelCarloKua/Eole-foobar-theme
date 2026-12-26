// Dark, grainy covers must stay dark: every point has to lie between the darkest and the brightest of the picture. node dark.js
const fs=require('fs');global.window={};global.gdi={};
eval(fs.readFileSync(__dirname+'/../../themes/eole/js/JSvisuals.js','utf8')+';global.EV=EoleVisuals;global.EF=EoleFlow');
const v=new EV(fs.readFileSync(__dirname+'/../../themes/eole/js/JSvisuals.wasm')),S=480;let bad=0;
for(const most of [1,3,12,40,255]){
	const p=new Uint8Array(S*S*4);for(let i=0;i<p.length;i++)p[i]=i%4==3?255:Math.floor(Math.random()*(most+1));
	const at=v.keep('t',v.turned(p,S,0));let wrong=0,seen=0;
	for(let k=0;k<12;k++){EF(v,{w:1240,h:760,back:0,size:440+k,cy:290,at:5+k/11,count:11,tex:()=>[at,S],flip:k>8?(k-8)/4:0,panel:[at,S,S,320]});const o=v.pixels();for(let i=0;i<o.length;i++)if(i%4<3){seen++;if(o[i]>most)wrong++}}
	console.log('brightest',most,'wrong points',wrong,'of',seen);bad+=wrong;
}
// the mixing of two colours, against exact arithmetic
v.size(64,1);let off=0;for(let n=0;n<200000;n++){const a=Math.random()*0x1000000|0,b=Math.random()*0x1000000|0,k=Math.random()*257|0,px=new Uint32Array(v.pixels().buffer,v.at,1);px[0]=a|0xFF000000;v.wasm.box(0,0,1,1,b,k);const r=new Uint32Array(v.pixels().buffer,v.at,1)[0];for(const s of [0,8,16]){const x=a>>s&255,y=b>>s&255;off=Math.max(off,Math.abs((r>>>s&255)-(x+(y-x)*k/256)))}}
console.log('mixing is off by at most',off.toFixed(2));process.exit(bad||off>1.01?1:0);
