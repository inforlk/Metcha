"""Genera los tres paneles de Quaterna (Pure, Mono, Grid) y src/quaterna/layout.hpp en mm.
Mismo lenguaje visual que Metcha Gemina. Necesita fontTools y DejaVu Sans.
"""
from pathlib import Path
from math import hypot
from itertools import combinations
from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen

ROOT=Path(__file__).resolve().parents[2]
W,H=162.56,128.5  # 32 HP
CENTER=W/2
KNOB=10.4
P={};D={};LABELS=[];SCREENS=[]
def control(name,x,y,d):
    P[name]=(x,y);D[name]=d
def text_label(text,x,y,size,style='normal'):
    LABELS.append((text,x,y,size,style))
text_label('Q U A T E R N A',CENTER,7.6,4.4,'logo')
# Cuatro bloques: pantalla, fila de mandos y, debajo de cada mando, el jack que lo modula.
SW,SH=73.5,26.3
for i in range(4):
    x0=5.0 if i%2==0 else W-5.0-SW
    y0=10.9 if i<2 else 10.9+SH+25.25
    n=str(i+1)
    SCREENS.append((x0,y0,SW,SH))
    ky=y0+SH+6.75   # mandos
    ty=ky+8.1       # rótulos, entre el mando y su jack
    jy=ky+12.8      # jacks
    for k,label in enumerate(['RATE','PHASE','RISE','SMOOTH','DEPTH']):
        x=x0+5.6+12.4*k
        control(f'{label}{n}_PARAM',x,ky,KNOB)
        text_label(label,x,ty,2.4)
        control(f'{label}{n}_INPUT',x,jy,7.6)
    # Botones en su propia columna, con la luz a la izquierda.
    bx=x0+68.6
    for label,by,ly in [('MODE',ky+.7,ky-3.2),('SYNC',jy-.2,ty)]:
        control(f'{label}{n}_PARAM',bx,by,5.7)
        control(f'{label}{n}_LIGHT',bx-5.2,by,2.3)
        text_label(label,bx,ly,2.4)
# Abajo del todo: entradas a la izquierda y salidas a la derecha, en su recuadro.
JY=119.6
def jack(name,x,label,kind,size=1.95):
    control(f'{name}_{kind}',x,JY,7.6)
    text_label(label,x,JY+6.5,size)
for k,(n,label) in enumerate([('ALL_RATE','ALL RATE'),('CLOCK','CLOCK'),('RESET','RESET'),('ALL_DEPTH','ALL DEPTH')]+[(f'TRIG{i}',f'TRIG {i}') for i in range(1,5)]):
    jack(n,6.3+8.75*k,label,'INPUT',1.72 if label.startswith('ALL') else 1.95)
OUTX,OUTP=77.0,8.8
for k,(n,label) in enumerate([(f'OUT{i}',f'OUT {i}') for i in range(1,5)]+[('POLY','POLY'),('MIX','MIX')]+[(f'END{i}',f'END {i}') for i in range(1,5)]):
    jack(n,OUTX+OUTP*k,label,'OUTPUT')

for n,(x,y) in P.items():
    r=D[n]/2
    assert min(x-r,y-r,W-x-r,H-y-r)>=.3,(n,x,y)
    for sx,sy,sw,sh in SCREENS:
        dx=max(sx-x,0,x-sx-sw);dy=max(sy-y,0,y-sy-sh)
        assert hypot(dx,dy)>=r+.9,(n,'choca con pantalla')
for a,b in combinations(P,2):
    dist=hypot(P[a][0]-P[b][0],P[a][1]-P[b][1])
    assert dist>=(D[a]+D[b])/2+.6,(a,b,dist)
assert len(P)==28+8+28+10,len(P)

FONT_DIR=Path('/usr/share/fonts/truetype/dejavu')
fonts={}
for key,f in [('normal','DejaVuSansCondensed-Bold.ttf'),('logo','DejaVuSans.ttf')]:
    font=TTFont(FONT_DIR/f)
    fonts[key]=(font.getGlyphSet(),font.getBestCmap(),font['head'].unitsPerEm)
EXTENTS={}
def glyph_text(text,x,y,size,style,color):
    glyphs,cmap,units=fonts[style]
    sc=size/units
    widths=[glyphs[cmap[ord(c)]].width*sc for c in text]
    cur=x-sum(widths)/2
    EXTENTS[(text,x,y)]=(cur,cur+sum(widths))
    paths=[]
    for c,w in zip(text,widths):
        pen=SVGPathPen(glyphs)
        glyphs[cmap[ord(c)]].draw(TransformPen(pen,(sc,0,0,-sc,cur,y)))
        if pen.getCommands():paths.append(f'<path fill="{color}" d="{pen.getCommands()}"/>')
        cur+=w
    return ''.join(paths)
def svg(w,h,inner):
    return f'<?xml version="1.0" encoding="UTF-8"?>\n<svg xmlns="http://www.w3.org/2000/svg" width="{w}mm" height="{h}mm" viewBox="0 0 {w} {h}">\n{inner}\n</svg>\n'
def rect(x,y,w,h,fill,rx=0,stroke=None,sw=.2):
    return f'<rect x="{x:.3f}" y="{y:.3f}" width="{w:.3f}" height="{h:.3f}" rx="{rx}" fill="{fill}"'+(f' stroke="{stroke}" stroke-width="{sw}"' if stroke else '')+'/>'
def line(x1,y1,x2,y2,c,sw=.20):
    return f'<line x1="{x1:.3f}" y1="{y1:.3f}" x2="{x2:.3f}" y2="{y2:.3f}" stroke="{c}" stroke-width="{sw}" stroke-linecap="round"/>'
def circle(x,y,r,fill,stroke=None,sw=.2):
    return f'<circle cx="{x:.3f}" cy="{y:.3f}" r="{r:.3f}" fill="{fill}"'+(f' stroke="{stroke}" stroke-width="{sw}"' if stroke else '')+'/>'
# Colores de Gemina 2.0.2.
themes=[('Pure','#222326','#eeeff0','#55575b'),('Mono','#f1eadd','#242527','#c4bcb0'),('Grid','#121d21','#edf2f2','#35484c')]
for file,bg,fg,divider in themes:
    items=[rect(0,0,W,H,bg)]
    for x,y,w,h in SCREENS:
        items.append(rect(x-.65,y-.65,w+1.3,h+1.3,'#0c0e0f',1.45,divider,.34))
        items.append(rect(x,y,w,h,'#050505',.7))
    items.append(rect(OUTX-4.75,114.6,OUTP*9+9.5,12.7,'none',1.3,divider,.24))
    for n,(x,y) in P.items():
        if n.endswith('_LIGHT'):items.append(circle(x,y,1.1,'#101416',divider,.24))
    for t,x,y,size,style in LABELS:
        items.append(glyph_text(t,x,y,size,style,fg))
    (ROOT/f'res/Quaterna/{file}.svg').write_text(svg(W,H,''.join(items)))
ext=[(k,v) for k,v in EXTENTS.items()]
for (a,(a0,a1)),(b,(b0,b1)) in combinations(ext,2):
    if a[2]==b[2]:assert a1+.45<=b0 or b1+.45<=a0,(a,b,'textos pegados')
for (t,x,y),(a0,a1) in ext:assert a0>1.2 and a1<W-1.2,t
c=KNOB/2
s=circle(c,c,c-.05,'#0b0e11','#777d81',.22)+circle(c,c,c-.5,'#34393c','#575e63',.22)+circle(c,c,c-.85,'#34383b')
s+=line(c,c*.18,c,c*.60,'#f1f3f5',.38)
(ROOT/'res/Quaterna/components/Knob.svg').write_text(svg(KNOB,KNOB,s))
out=['// Generado por tools/quaterna/make_panel.py; milímetros.','#pragma once','#include <rack.hpp>','namespace metcha_quaterna_layout {']
def arr(name,suffix,labels=None):
    out.append(f'static const rack::math::Vec {name}[4] = {{'+', '.join('{%.3ff, %.3ff}'%P[f'{name}{i+1}_{suffix}'] for i in range(4))+'};')
def emit_arrays(tag,names,suffix):
    out.append(f'namespace {tag} {{')
    for n in names:arr(n,suffix)
    out.append('}')
emit_arrays('param',['RATE','PHASE','RISE','SMOOTH','DEPTH','MODE','SYNC'],'PARAM')
emit_arrays('light',['MODE','SYNC'],'LIGHT')
emit_arrays('in',['TRIG','RATE','PHASE','RISE','SMOOTH','DEPTH'],'INPUT')
emit_arrays('out',['OUT','END'],'OUTPUT')
for n in ['CLOCK_INPUT','RESET_INPUT','ALL_RATE_INPUT','ALL_DEPTH_INPUT','POLY_OUTPUT','MIX_OUTPUT']:
    out.append('static const rack::math::Vec %s(%.3ff, %.3ff);'%(n,*P[n]))
out.append('static const rack::math::Vec SCREEN_POS[4] = {'+', '.join('{%.3ff, %.3ff}'%(s[0],s[1]) for s in SCREENS)+'};')
out.append('static const rack::math::Vec SCREEN_SIZE(%.3ff, %.3ff);'%(SW,SH))
out.append('}')
(ROOT/'src/quaterna/layout.hpp').write_text('\n'.join(out)+'\n')
print(f'3 paneles; {len(P)} posiciones comprobadas.')
