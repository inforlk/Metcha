const fs=require('fs'),sharp=require('sharp');
const read=f=>fs.readFileSync(f,'utf8');
let s=read('res/MetchaGemina.svg').split('</svg>')[0].replace('142.24mm','1138').replace('128.5mm','1028');
for(const [,n,X,Y] of read('src/layout.hpp').matchAll(/Vec (\w+)\(([\d.]+)f, ([\d.]+)f\)/g)){
 const x=+X,y=+Y;
 if(n.endsWith('_LIGHT')){
 const color=/PEAK|PULSE/.test(n)?'#f6d456':/RED|CHORD/.test(n)?'#ff742f':'#7ac674';
 s+='<circle cx="'+x+'" cy="'+y+'" r=".88" fill="'+color+'"/>';continue;}
 const k=/INPUT|OUTPUT/.test(n)?'Jack':/_ATT_/.test(n)?'Trim':/COARSE|RATIO_PARAM/.test(n)?'KnobBig':/ENC_PARAM/.test(n)?'Encoder':/MODB_PARAM/.test(n)?'KnobMacro':/FINE|SHAPE|INTFM|FOLD_PARAM/.test(n)?'Knob':'Button_0';
 const t=read('res/components/'+k+'.svg'),w=parseFloat(t.split('width="')[1]),h=parseFloat(t.split('height="')[1]);
 s+='<g transform="translate('+(x-w/2)+' '+(y-h/2)+')">'+t.split(/<svg[^>]*>/)[1].split('</svg>')[0]+'</g>';
}
const font=[...read('src/LcdFont.hpp').matchAll(/\{(0x[\da-fA-Fx,]+)\}/g)].map(m=>m[1].split(',').map(Number));
s+='<rect x="38.6" y="14.1" width="65.04" height="16.8" fill="#0d0a08"/>';
for(let c=0;c<8;c++)for(let y=0;y<7;y++)for(let x=0;x<5;x++){
const on=font[' GEMINA '.charCodeAt(c)-32][y]&(16>>x);
s+='<rect x="'+(71.12+(c*6+x-23.42)*.903)+'" y="'+(22.5+(y-3.42)*.903)+'" width=".759" height=".759" fill="'+(on?'#ff8a3d':'#21140d')+'"/>';}
sharp(Buffer.from(s+'</svg>')).png().toFile('res/preview.png');
