// Vista previa del panel con controles y pantallas dibujadas (no es una captura de Rack).
// node tools/render_preview.js salida.png [Pure|Mono|Grid|all]
const fs=require('fs'),path=require('path');const {chromium}=require('playwright');
const R=path.resolve(__dirname,'../..');const rd=f=>fs.readFileSync(path.join(R,f),'utf8');
const LCD={Pure:'#e9f0fa',Mono:'#ffe1aa',Grid:'#62e6d5'},LED={Pure:'#e9f0fa',Mono:'#ffac44',Grid:'#62e6d5'};
const S=.75; // px de Rack: 75/25.4 px por mm
const PX=25.4/75;
const warp=(t,m)=>t/(t+(1-t)*(1-m)/m);
// [x,y,medio,tipo] tipo 1 = curva en S
const shapes=[
 {p:[[0,0,.5,1],[.5,1,.5,1],[1,0]],l:['1','1.00 Hz','FREE','0-10V','GRID 8'],ph:.32},
 {p:[[0,0,.88],[.125,1,.8],[.5,.18,.5],[.5,.72,.78],[.75,.1,.5],[.75,.45,.75],[1,0]],l:['2','1/4','TRIG','0-10V','GRID 8'],ph:.17},
 {p:[[0,1,.5],[.125,1,.5],[.125,.35,.5],[.25,.35,.5],[.25,.75,.5],[.375,.75,.5],[.375,.1,.5],[.5,.1,.5],[.5,.9,.5],[.625,.9,.5],[.625,.5,.5],[.75,.5,.5],[.75,.65,.5],[.875,.65,.5],[.875,.2,.5],[1,.2]],l:['3','1 BAR','FREE','±5V','GRID 8'],ph:.55},
 {p:[[0,0,.9],[.06,1,.5],[.22,1,.82],[.55,.42,.5],[.78,.42,.8],[1,0]],l:['4','1/2','ONE','0-10V','GRID 16'],ph:.7}];
function screen(s,c,w,h){
 const mix=(a)=>`fill="${c}" fill-opacity="${a}"`;
 let o='';const top=12,x0=6,x1=w-6,y0=top+4,y1=h-5;const X=x=>x0+(x1-x0)*x,Y=y=>y1-(y1-y0)*y;
 const T=(x,t,al,a=.85,sz=8)=>`<text x="${x}" y="9.2" font-size="${sz}" font-family="DejaVu Sans" text-anchor="${al}" ${mix(a)}>${t}</text>`;
 o+=`<rect x="4" y="2.4" width="9" height="9" rx="1.5" fill="${c}"/><text x="8.5" y="9.7" font-size="8" font-weight="bold" font-family="DejaVu Sans" text-anchor="middle" fill="#08090a">${s.l[0]}</text>`;
 o+=T(18,s.l[1],'start',1)+T(66,s.l[2],'start',.6);
 o+=T(w-92,s.l[3],'middle',.7)+T(w-55,s.l[4],'middle',.7)+T(w-6,'SHAPE','end',.95);
 const g=+s.l[4].split(' ')[1];
 for(let i=0;i<=g;i++)o+=`<line x1="${X(i/g)}" x2="${X(i/g)}" y1="${y0}" y2="${y1}" stroke="${c}" stroke-opacity="${i%(g/4)?.10:.22}" stroke-width=".6"/>`;
 for(let i=0;i<=4;i++)o+=`<line y1="${Y(i/4)}" y2="${Y(i/4)}" x1="${x0}" x2="${x1}" stroke="${c}" stroke-opacity="${i%2?.10:.22}" stroke-width=".6"/>`;
 let d='',v=0;const f=(a,b,t)=>{const u=warp(t,a[2]);return a[1]+(b[1]-a[1])*(a[3]?(1-Math.cos(Math.PI*u))/2:u)};
 s.p.forEach((a,i)=>{const b=s.p[i+1];if(!b)return;for(let k=0;k<=24;k++){const t=k/24;d+=(d?'L':'M')+X(a[0]+(b[0]-a[0])*t)+' '+Y(f(a,b,t))}
  if(b[0]>a[0]&&s.ph>=a[0]&&s.ph<=b[0])v=f(a,b,(s.ph-a[0])/(b[0]-a[0]))});
 o+=`<path d="${d}L${X(1)} ${y1}L${X(0)} ${y1}Z" ${mix(.13)}/><path d="${d}" fill="none" stroke="${c}" stroke-width="1.3" stroke-linejoin="round"/>`;
 s.p.forEach((a,i)=>{const b=s.p[i+1];if(b&&b[0]-a[0]>.03&&Math.abs(a[1]-b[1])>.05)o+=`<circle cx="${X((a[0]+b[0])/2)}" cy="${Y(f(a,b,.5))}" r="1.5" fill="#050505" stroke="${c}" stroke-opacity=".7" stroke-width=".8"/>`});
 s.p.forEach(a=>o+=`<circle cx="${X(a[0])}" cy="${Y(a[1])}" r="2.1" fill="${c}"/>`);
 o+=`<line x1="${X(s.ph)}" x2="${X(s.ph)}" y1="${y0}" y2="${y1}" stroke="#fff" stroke-opacity=".45" stroke-width=".8"/><circle cx="${X(s.ph)}" cy="${Y(v)}" r="5" ${mix(.25)}/><circle cx="${X(s.ph)}" cy="${Y(v)}" r="2.6" fill="#fff"/>`;
 return o}
const angles={RATE:[0,20,-30,45],PHASE:[-149,-149,-149,-149],RISE:[-149,-149,-149,-60],SMOOTH:[-149,-149,-110,-149],DEPTH:[149,149,149,90]};
function panel(th){
 const L=rd('src/quaterna/layout.hpp');let s=rd(`res/Quaterna/${th}.svg`).replace(/<\?xml.*?\?>/,'').split('</svg>')[0];
 const inner=f=>rd(`res/Quaterna/components/${f}.svg`).replace(/^[\s\S]*?<svg[^>]*>/,'').replace('</svg>','');
 const put=(f,x,y,d,a=0)=>s+=`<g transform="translate(${x-d/2} ${y-d/2}) rotate(${a} ${d/2} ${d/2})">${inner(f)}</g>`;
 let ns='';for(const ln of L.split('\n')){let m;
  if(m=ln.match(/^namespace (\w+)/))ns=m[1];else if(ln=='}')ns='';
  if(!/Vec/.test(ln)||/SCREEN/.test(ln))continue;
  const name=ln.match(/Vec (\w+)/)[1];const v=[...ln.matchAll(/([\d.]+)f, ([\d.]+)f/g)].map(m=>[+m[1],+m[2]]);
  v.forEach(([x,y],i)=>{if(ns=='light')s+=`<circle cx="${x}" cy="${y}" r=".88" fill="${LED[th]}" opacity="${name=='MODE'?[.12,.55,.12,.95][i]:[.12,.95,.95,.95][i]}"/>`;
   else if(ns=='param')name=='MODE'||name=='SYNC'?put('Button_0',x,y,5.7):put('Knob',x,y,10.4,angles[name][i]);
   else put('Jack',x,y,7.6)})}
 const pos=[...L.match(/SCREEN_POS.*/)[0].matchAll(/([\d.]+)f, ([\d.]+)f/g)].map(m=>[+m[1],+m[2]]);const sz=L.match(/SCREEN_SIZE\(([\d.]+)f, ([\d.]+)f/);
 pos.forEach(([x,y],i)=>s+=`<g transform="translate(${x} ${y}) scale(${PX})">${screen(shapes[i],LCD[th],sz[1]/PX,sz[2]/PX)}</g>`);
 return s+'</svg>'}
(async()=>{const [out,th='Pure']=process.argv.slice(2);const list=th=='all'?['Pure','Mono','Grid']:[th];
 const W=th=='all'?620:1000;const b=await chromium.launch();const p=await b.newPage({viewport:{width:(W+20)*list.length+20,height:Math.round(W*128.5/162.56)+40},deviceScaleFactor:2});
 await p.setContent(`<style>body{margin:20px;background:#14171c;display:flex;gap:20px}svg{display:block;width:${W}px;height:auto}</style>`+list.map(panel).join(''));
 await p.screenshot({path:out});await b.close()})();
