// Vista previa (no es una captura de Rack): node render_preview.js salida.png [Pure|Mono|Grid|all]
const fs=require('fs'),path=require('path');const {chromium}=require('playwright');
const R=path.resolve(__dirname,'../..'),rd=f=>fs.readFileSync(path.join(R,f),'utf8'),L=JSON.parse(rd('tools/plexa/layout.json'));
const LCD={Pure:'#e9f0fa',Mono:'#ffe1aa',Grid:'#62e6d5'},LEDC={Pure:'#e9f0fa',Mono:'#ffac44',Grid:'#62e6d5'},PX=25.4/75;
const SEL=3; // ranura seleccionada (índice)
const FX=[['FILTER','A',['CUTOFF','RESO','TYPE']],['DRIVE','A',['DRIVE','TONE','MODEL']],['EXT','B',['SEND','RETURN','WIDTH']],['STUTTER','A+B',['LENGTH','PITCH','DECAY']],['DELAY','B',['TIME','FEEDBK','COLOR']],['REVERB','A+B',['SIZE','DECAY','DAMP']]];
const ON=[1,1,1,1,1,0];
const kit=c=>({
 T:(x,y,t,al='start',a=.85,sz=7.5,w='normal',f=c)=>`<text x="${x}" y="${y}" font-size="${sz}" font-weight="${w}" font-family="DejaVu Sans" text-anchor="${al}" fill="${f}" fill-opacity="${a}">${t}</text>`,
 B:(x,y,n,on=1)=>`<rect x="${x}" y="${y}" width="9" height="9" rx="1.5" fill="${c}" fill-opacity="${on?1:.35}"/><text x="${x+4.5}" y="${y+7.3}" font-size="8" font-weight="bold" font-family="DejaVu Sans" text-anchor="middle" fill="#08090a">${n}</text>`,
 l:(x1,y1,x2,y2,a,w=.6)=>`<line x1="${x1}" y1="${y1}" x2="${x2}" y2="${y2}" stroke="${c}" stroke-opacity="${a}" stroke-width="${w}"/>`});
function route(c,w,h){const {T}=kit(c);let o='';const ya=22,yb=41,X=i=>(L.SC[i]-L.S.ROUTE[0])/PX,J=['=','x','m','x','='],cw=X(1)-X(0);
 const A=`stroke="${c}" fill="none" stroke-width="2"`,sA='stroke-opacity="1"',sB='stroke-opacity=".42"';let top=sA,bot=sB;
 const seg=(x1,y1,x2,y2,s)=>`<path d="M${x1} ${y1}C${(x1+x2)/2} ${y1} ${(x1+x2)/2} ${y2} ${x2} ${y2}" ${A} ${s}/>`;
 o+=`<rect x="${X(SEL)-cw/2+1}" y="1" width="${cw-2}" height="${h-2}" rx="2.5" fill="${c}" fill-opacity=".10" stroke="${c}" stroke-opacity=".8" stroke-width=".9"/>`;
 o+=T(4,ya+2.6,'A','start',1,7.5)+T(4,yb+2.6,'B','start',.6,7.5)+seg(12,ya,X(0),ya,top)+seg(12,yb,X(0),yb,bot);
 J.forEach((j,i)=>{const a=X(i)+7,b=X(i+1)-7;o+=seg(X(i),ya,a,ya,top)+seg(X(i),yb,a,yb,bot);
  if(j=='x'){o+=seg(a,yb,b,ya,bot)+`<path d="M${a} ${ya}C${(a+b)/2} ${ya} ${(a+b)/2} ${yb} ${b} ${yb}" stroke="#101214" fill="none" stroke-width="5"/>`+seg(a,ya,b,yb,top);[top,bot]=[bot,top]}
  else{o+=seg(a,ya,b,ya,top)+seg(a,yb,b,yb,bot);if(j=='m')o+=`<path d="M${(a+b)/2} ${ya}V${yb}" ${A} stroke-opacity=".7" stroke-dasharray="0.1 3.6" stroke-linecap="round"/>`+[ya,yb].map(y=>`<circle cx="${(a+b)/2}" cy="${y}" r="2.4" fill="#050505" stroke="${c}" stroke-width="1.1"/>`).join('')}
  o+=seg(b,ya,X(i+1),ya,top)+seg(b,yb,X(i+1),yb,bot)});
 const xe=w-8;o+=seg(X(5),ya,xe,ya,top)+seg(X(5),yb,xe,yb,bot)+`<path d="M${xe} ${ya-1}V${yb+1}" ${A} stroke-opacity=".8"/><rect x="${xe-3.5}" y="${(ya+yb)/2-2}" width="7" height="4" rx="1" fill="${c}"/>`;
 FX.forEach((f,i)=>{const one=f[1]!='A+B',y=f[1]=='B'?yb-6.5:ya-6.5,hh=one?13:yb-ya+13,s=i==SEL,al=ON[i]?1:.45;
  o+=`<rect x="${X(i)-8}" y="${y}" width="16" height="${hh}" rx="2.5" fill="${s?c:'#14171a'}" stroke="${c}" stroke-opacity="${al}" stroke-width="1.1"/>`+T(X(i),y+hh/2+3,i+1,'middle',al,8.5,'bold',s?'#08090a':c)+T(X(i),11,f[0],'middle',al,8);
  [0,1].forEach(k=>o+=T(X(i)+(k-.5)*10.1/PX,h-4.5,f[2][k],'middle',ON[i]?.85:.45,6.7))});return o}
function curve(c,w,h){const {T,B,l}=kit(c);let o=B(4,2.4,SEL+1)+T(18,9.7,'1/4','start',1)+T(36,9.7,'SYNC','start',.6)+T(62,9.7,'→ LENGTH','start',.95)+T(110,9.7,'DECAY 40','start',.6)+T(w-6,9.7,'SHAPE','end',.95);
 const x0=6,x1=w-6,y0=17,y1=h-6,X=x=>x0+(x1-x0)*x,Y=y=>y1-(y1-y0)*y;
 for(let i=0;i<=16;i++)o+=l(X(i/16),y0,X(i/16),y1,i%4?.10:.22);for(let i=0;i<=4;i++)o+=l(x0,Y(i/4),x1,Y(i/4),i%2?.10:.22);
 const p=[[0,0,.88],[.125,1,.8],[.5,.18,.5],[.5,.72,.78],[.75,.1,.5],[.75,.45,.75],[1,0]],ph=.17,wr=(t,m)=>t/(t+(1-t)*(1-m)/m),f=(a,b,t)=>a[1]+(b[1]-a[1])*wr(t,a[2]);let d='',v=0;
 p.forEach((a,i)=>{const b=p[i+1];if(!b)return;for(let k=0;k<=24;k++)d+=(d?'L':'M')+X(a[0]+(b[0]-a[0])*k/24)+' '+Y(f(a,b,k/24));if(b[0]>a[0]&&ph>=a[0]&&ph<=b[0])v=f(a,b,(ph-a[0])/(b[0]-a[0]))});
 o+=`<path d="${d}L${X(1)} ${y1}L${X(0)} ${y1}Z" fill="${c}" fill-opacity=".13"/><path d="${d}" fill="none" stroke="${c}" stroke-width="1.4" stroke-linejoin="round"/>`;
 p.forEach((a,i)=>{const b=p[i+1];if(b&&b[0]-a[0]>.03)o+=`<circle cx="${X((a[0]+b[0])/2)}" cy="${Y(f(a,b,.5))}" r="1.7" fill="#050505" stroke="${c}" stroke-opacity=".7" stroke-width=".8"/>`});
 p.forEach(a=>o+=`<circle cx="${X(a[0])}" cy="${Y(a[1])}" r="2.3" fill="${c}"/>`);
 return o+l(X(ph),y0,X(ph),y1,.45,.8)+`<circle cx="${X(ph)}" cy="${Y(v)}" r="5" fill="${c}" fill-opacity=".25"/><circle cx="${X(ph)}" cy="${Y(v)}" r="2.7" fill="#fff"/>`}
function steps(c,w,h){const {T,B,l}=kit(c);let o=T(6,9.7,'STEPS 32','start',1)+T(51,9.7,'1/16','start',.6)+T(77,9.7,'SW 54%','start',.6)+T(116,9.7,'VARY 20%','start',.6)+T(w-6,9.7,'LOCK','end',.95);
 const x0=18,y0=17,cw=(w-x0-5)/32,rh=(h-y0-5)/6;const pat=['11111111111111111111111111111111','10001000100010001000100010001010','00110000001100000011000000110011','00000000000000110000000000001111','00000010000000100000001000000010','00000000000000001111111111111111'];
 const pr={'1,30':.5,'2,30':.5,'2,31':.5,'3,12':.3,'4,14':.6,'4,30':.6,'2,10':.7,'2,11':.7,'3,28':.75};const head=13;
 for(let r=0;r<6;r++){const y=y0+r*rh;if(r==SEL)o+=`<rect x="2.5" y="${y-.6}" width="${w-5}" height="${rh-.3}" rx="1.5" fill="${c}" fill-opacity=".10"/>`;o+=T(10,y+rh/2+2.5,r+1,'middle',r==SEL?1:.6,7.5,r==SEL?'bold':'normal');
  for(let i=0;i<32;i++){const x=x0+i*cw,W=cw-1.4,H=rh-3.2,on=+pat[r][i],q=pr[r+','+i]||1,al=ON[r]?(i==head?1:.78):.3;
   o+=`<rect x="${x}" y="${y+.8}" width="${W}" height="${H}" rx=".9" fill="${c}" fill-opacity="${i%8<4?.13:.07}"/>`;if(on)o+=`<rect x="${x}" y="${y+.8+H*(1-q)}" width="${W}" height="${H*q}" rx=".9" fill="${c}" fill-opacity="${al}"/>`}}
 return o+`<rect x="${x0+head*cw-1.2}" y="${y0-1.6}" width="${cw+1}" height="${rh*6+.6}" rx="1.2" fill="none" stroke="#fff" stroke-opacity=".75" stroke-width=".9"/>`}
function slot(c,w,h,i){const {T,B}=kit(c),f=FX[i];let o=B(3.5,2.6,i+1,ON[i])+T(16,10,f[0],'start',ON[i]?1:.5,8.4)+T(w-4,10,f[1],'end',.6,7.5);
 f[2].forEach((t,k)=>o+=T(w/2+(k-1)*11/PX,24.4,t,'middle',ON[i]?.9:.5,6.7));if(i==SEL)o+=`<rect x=".5" y=".5" width="${w-1}" height="${h-1}" rx="2" fill="none" stroke="${c}" stroke-width="1.2"/>`;return o}
const ang={P1:[40,75,0,-60,-20,60],P2:[-50,10,0,0,20,30],P3:[-149,-40,0,-30,-60,-10],RATE:[0,20,-30,45,10,-60],DEPTH:[80,20,-149,110,0,-149],MIX:[149,100,149,149,-10,-40],G:{'SCENE':-149,'A / B':0,'MIX':149,'LEVEL':30}};
function panel(th){let s=rd(`res/Plexa/${th}.svg`).replace(/<\?xml.*?\?>/,'').split('</svg>')[0];
 const put=(f,x,y,d,a=0)=>s+=`<g transform="translate(${x-d/2} ${y-d/2}) rotate(${a} ${d/2} ${d/2})">${rd(`res/Plexa/components/${f}.svg`).replace(/^[\s\S]*?<svg[^>]*>/,'').replace('</svg>','')}</g>`;
 for(const [n,[x,y,d,k]] of Object.entries(L.P)){const [a,b]=n.split('_');
  if(k=='light')s+=`<circle cx="${x}" cy="${y}" r=".88" fill="${LEDC[th]}" opacity="${ON[b-1]?.95:.12}"/>`;
  else if(k=='button')put('Button_0',x,y,d);else if(k=='jack')put('Jack',x,y,d);else put('Knob',x,y,d,a=='G'?ang.G[b]:ang[a][b-1])}
 for(const [n,[x,y,w,h]] of Object.entries(L.S)){const c=LCD[th],W=w/PX,H=h/PX;s+=`<g transform="translate(${x} ${y}) scale(${PX})">${n=='ROUTE'?route(c,W,H):n=='CURVE'?curve(c,W,H):n=='STEPS'?steps(c,W,H):slot(c,W,H,n[4]-1)}</g>`}
 return s+'</svg>'}
(async()=>{const [out,th='Pure']=process.argv.slice(2),list=th=='all'?['Pure','Mono','Grid']:[th],W=th=='all'?760:1025,hh=W*L.H/L.W;
 const b=await chromium.launch(),p=await b.newPage({viewport:{width:W+40,height:Math.round((hh+20)*list.length+20)},deviceScaleFactor:2});
 await p.setContent(`<style>body{margin:20px;background:#14171c;display:flex;flex-direction:column;gap:20px}svg{display:block;width:${W}px;height:auto}</style>`+list.map(panel).join(''));
 await p.screenshot({path:out});await b.close()})();
