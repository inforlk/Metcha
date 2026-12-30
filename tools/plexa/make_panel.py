"""Genera los paneles de Plexa (Pure, Mono, Grid), src/plexa/layout.hpp y tools/plexa/layout.json (mm).
Mismo lenguaje visual que Quaterna y Bina. Necesita fontTools y DejaVu Sans."""
import json
from pathlib import Path
from math import hypot
from itertools import combinations
from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
ROOT=Path(__file__).resolve().parents[2]
HP=28;W,H=HP*5.08,128.5
KNOB,JACK,BTN,LED=9.2,7.6,5.7,2.3
P={};LABELS=[];SCREENS={};BOXES=[]
def ctl(name,kind,x,y):P[name]=(x,y,{'knob':KNOB,'jack':JACK,'button':BTN,'light':LED}[kind],kind)
def lab(t,x,y,s=2.4,st='normal'):LABELS.append((t,x,y,s,st))
lab('P L E X A',W/2,7.6,4.4,'logo')
M=4.2;IW=W-2*M
CWID=63.0;GAP=2.4
SCREENS['CURVE']=(M,10.9,CWID,31.0)
SCREENS['STEPS']=(M+CWID+GAP,10.9,IW-CWID-GAP,31.0)
SCREENS['ROUTE']=(M,44.6,IW,21.6)
SG=1.2;SW=(IW-5*SG)/6;BY,BH=68.2,37.6;SC=[]
for i in range(6):
    n=str(i+1);x0=M+i*(SW+SG);c=x0+SW/2;SC.append(c)
    BOXES.append((x0,BY,SW,BH))
    for k in range(2):
        X=c+(k-.5)*10.1
        ctl(f'P{k+1}_{n}','knob',X,BY+6.1)
        l=['DEPTH','MIX'][k];ctl(f'{l}_{n}','knob',X,BY+16.8);lab(l,X,BY+24.6,2.2)
        l=['CV','GATE'][k];ctl(f'{l}_{n}','jack',X,BY+30.0);lab(l,X,BY+36.4,2.1)
GY=114.4;LY=121.9
groups=[('in',[('IN L','jack'),('IN R','jack')]),('in',[('CLOCK','jack'),('RESET','jack')]),
 ('in',[('VARY','jack'),('SCENE','jack')]),('in',[('MIX','knob'),('MIX CV','jack')]),
 ('loop',[('SEND','jack'),('RTN','jack')]),('out',[('CURVES','jack'),('OUT L','jack'),('OUT R','jack')])]
cw={'jack':9.6,'knob':10.6}
tot=sum(cw[k] for _,g in groups for _,k in g);gg=(IW-tot-1.0)/(len(groups)-1)
print('separación entre grupos',round(gg,2));assert gg>=.9
x=M+.5
for kind,g in groups:
    x0=x
    for l,k in g:
        ctl('G_'+l,k,x+cw[k]/2,GY);lab({'MIX CV':'CV'}.get(l,l),x+cw[k]/2,LY,2.1);x+=cw[k]
    if kind!='in':BOXES.append((x0-.1,GY-6.0,x-x0+.2,15.4))
    x+=gg
for n,(x,y,d,_) in P.items():
    r=d/2;assert min(x-r,y-r,W-x-r,H-y-r)>=.3,n
    for s,(a,b,w,h) in SCREENS.items():
        assert hypot(max(a-x,0,x-a-w),max(b-y,0,y-b-h))>=r+.6,(n,s)
for a,b in combinations(P,2):
    d=hypot(P[a][0]-P[b][0],P[a][1]-P[b][1]);assert d>=(P[a][2]+P[b][2])/2+.4,(a,b,d)
fonts={}
for key,f in [('normal','DejaVuSansCondensed-Bold.ttf'),('logo','DejaVuSans.ttf')]:
    t=TTFont('/usr/share/fonts/truetype/dejavu/'+f);fonts[key]=(t.getGlyphSet(),t.getBestCmap(),t['head'].unitsPerEm)
EXT=[]
def gt(text,x,y,size,style,color):
    g,cm,u=fonts[style];sc=size/u;ws=[g[cm[ord(c)]].width*sc for c in text];cur=x-sum(ws)/2;EXT.append((text,y,cur,cur+sum(ws)));o=''
    for c,w in zip(text,ws):
        pen=SVGPathPen(g);g[cm[ord(c)]].draw(TransformPen(pen,(sc,0,0,-sc,cur,y)))
        if pen.getCommands():o+=f'<path fill="{color}" d="{pen.getCommands()}"/>'
        cur+=w
    return o
def rect(x,y,w,h,fill,rx=0,st=None,sw=.2):
    return f'<rect x="{x:.3f}" y="{y:.3f}" width="{w:.3f}" height="{h:.3f}" rx="{rx}" fill="{fill}"'+(f' stroke="{st}" stroke-width="{sw}"' if st else '')+'/>'
for file,bg,fg,dv in [('Pure','#222326','#eeeff0','#55575b'),('Mono','#f1eadd','#242527','#c4bcb0'),('Grid','#121d21','#edf2f2','#35484c')]:
    EXT.clear();it=[rect(0,0,W,H,bg)]
    for b in BOXES:it.append(rect(*b,'none',1.3,dv,.24))
    for n,(x,y,w,h) in SCREENS.items():
        if not n.startswith('SLOT'):it.append(rect(x-.65,y-.65,w+1.3,h+1.3,'#0c0e0f',1.45,dv,.34))
        it.append(rect(x,y,w,h,'#050505',.7))
    for n,(x,y,d,k) in P.items():
        if k=='light':it.append(f'<circle cx="{x:.3f}" cy="{y:.3f}" r="1.1" fill="#101416" stroke="{dv}" stroke-width=".24"/>')
    for l in LABELS:it.append(gt(*l,fg))
    (ROOT/f'res/Plexa/{file}.svg').write_text(f'<?xml version="1.0" encoding="UTF-8"?>\n<svg xmlns="http://www.w3.org/2000/svg" width="{W}mm" height="{H}mm" viewBox="0 0 {W} {H}">\n'+''.join(it)+'\n</svg>\n')
for a,b in combinations(EXT,2):
    if a[1]==b[1]:assert a[3]+.45<=b[2] or b[3]+.45<=a[2],(a,b,'textos pegados')
c=KNOB/2
k=f'<circle cx="{c}" cy="{c}" r="{c-.12}" fill="#0b0e11" stroke="#777d81" stroke-width=".22"/><circle cx="{c}" cy="{c}" r="{c-.5}" fill="#34393c" stroke="#575e63" stroke-width=".22"/><line x1="{c}" y1="{c*.18:.3f}" x2="{c}" y2="{c*.6:.3f}" stroke="#f1f3f5" stroke-width=".38" stroke-linecap="round"/>'
(ROOT/'res/Plexa/components/Knob.svg').write_text(f'<?xml version="1.0" encoding="UTF-8"?>\n<svg xmlns="http://www.w3.org/2000/svg" width="{KNOB}mm" height="{KNOB}mm" viewBox="0 0 {KNOB} {KNOB}">{k}</svg>\n')
(ROOT/'tools/plexa/layout.json').write_text(json.dumps({'SC':SC,'W':W,'H':H,'P':P,'S':SCREENS}))
out=['// Generado por tools/make_panel.py; milímetros.','#pragma once','#include <rack.hpp>','namespace L {']
V=lambda n:'{%.3ff, %.3ff}'%P[n][:2]
for n,l in [('P1','P1'),('P2','P2'),('DEPTH','DEPTH'),('MIX','MIX'),('CV','CV'),('GATE','GATE')]:
    out.append(f'static const rack::math::Vec {n}[6] = {{'+', '.join(V(f'{l}_{i+1}') for i in range(6))+'};')
for n in P:
    if n.startswith('G_'):out.append('static const rack::math::Vec M_%s(%.3ff, %.3ff);'%(n[2:].replace(' ','_'),*P[n][:2]))
for n,(x,y,w,h) in SCREENS.items():
    out.append(f'static const rack::math::Rect {n}(rack::math::Vec({x:.3f}f, {y:.3f}f), rack::math::Vec({w:.3f}f, {h:.3f}f));')
out.append('static const float COLUMN[6] = {'+', '.join('%.3ff'%(c-SCREENS['ROUTE'][0]) for c in SC)+'}; // centros de las ranuras dentro de ROUTE')
out.append('static const float KNOB_SPREAD = 5.05f; // del centro de la ranura a cada mando')
out.append('}')
(ROOT/'src/plexa/layout.hpp').write_text('\n'.join(out)+'\n')
print(HP,'HP;',len(P),'posiciones comprobadas')
