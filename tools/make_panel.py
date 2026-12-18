"""Generate Gemina's three minimalist panels and a shared mm layout.
Requires fontTools and DejaVu Sans. Vector text is converted to paths for Rack/NanoSVG.
Run from any directory; no DSP or module ID changes.
"""
from pathlib import Path
from math import hypot
from itertools import combinations
import re
from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen

ROOT=Path(__file__).resolve().parents[1]
W,H=142.24,128.5
CENTER=W/2
P={}
D={}
LABELS=[]
def control(name,x,y,d,label=None,base=None,size=2.65):
    P[name]=(x,y);D[name]=d
    if label: LABELS.append((label,x,base or y+d/2+3.4,size,'normal'))
def led(name,x,y):
    control(name,x,y,2.3)
def text_label(text,x,y,size,style='normal'):
    LABELS.append((text,x,y,size,style))
# Logo, screen, and paired editing / preset keys.
SCREEN=(35.0,12.0,72.24,22.0)
SCREEN_MENU=(50.0,34.9,42.24,3.8)
text_label('G E M I N A',CENTER,7.6,4.0,'logo')
for x,y,n,label,alt in [
 (12,18.3,'WAVEBANK','TABLE','SAVE'),(26,18.3,'SYNCPULSE','SYNC','STEP'),
 (12,33.2,'MODA','AUX','MORPH'),(26,33.2,'MULTI','CYCLE','LOAD'),
 (116.24,18.3,'COMBO','JOIN',''),(130.24,18.3,'TILT','TILT','DRIVE'),
 (116.24,33.2,'DELAY','ECHO',''),(130.24,33.2,'PERCDECAY','DETUNE','DECAY')]:
    control(n+'_PARAM',x,y,5.7)
    text_label(label,x,y-5.0,2.5)
    if alt:text_label(alt,x,y+6.25,2.12,'secondary')
text_label('CLICK FOR MENU',CENTER,37.45,2.1,'secondary')
led('RED_LIGHT',CENTER,40.5)
control('ENC_PARAM',CENTER,48.6,12.8)
text_label('PRESET',CENTER,58.4,2.45)
# Sound controls: one coherent row, two groups, eight original IDs.
for name,x,d,label in [('COARSE',12.4,16.4,'PITCH'),('FINE',30.0,12.0,'FINE'),('SHAPE1',46.1,12.0,'SHAPE 1'),('SHAPE2',62.3,12.0,'SHAPE 2'),('FOLD',79.9,12.0,'FOLD'),('INTFM',96,12.0,'FM 2>1'),('RATIO',113.6,12.0,'RATIO'),('MODB',130.5,16.4,'MACRO')]:
    control(name+'_PARAM',x,66.4,d,label,79.0,2.52)
for name,x,label in [('CHORD',20,'CHORD'),('PERC',45.5,'PERC'),('LFO',CENTER,'LFO'),('INTSYNC',96.74,'SYNC 1'),('QUANT',122.24,'QUANT')]:
    control(name+'_PARAM',x,87.0,5.7,label,94.0,2.5)
    if name=='LFO':
        led('LFO1_LIGHT',x-2.5,82.5);led('LFO2_LIGHT',x+2.5,82.5)
    else:led(name+'_LIGHT',x,82.5)
# Two rows, each with three inputs per side, two outputs in the middle.
# Trim remains directly beside its CV socket, not above an unrelated port.
def port(n,x,y,label,att=None,side='left',output=False):
    base=y+7.35
    if att:
        sign=1 if side=='left' else -1
        control(n+'_INPUT',x+sign*4.65,y,7.6)
        control(att+'_ATT_PARAM',x-sign*4.65,y,5.6)
    else:control(n+('_OUTPUT' if output else '_INPUT'),x,y,7.6)
    text_label(label,x,base,2.22)
for y,items in [
 (102.5,[('PITCH1',10.7,'V/OCT 1',None),('SYNC',28.0,'SYNC',None),('SHAPE1',45.3,'SHAPE 1','SHAPE1')]),
 (118.3,[('FM1',10.7,'FM','FM1'),('FOLDCV',28.0,'FOLD CV','FOLDCV'),('FOLD',45.3,'FOLD IN',None)])]:
    for n,x,l,a in items:port(n,x,y,l,a)
for y,items in [
 (102.5,[('MODA',96.94,'AUX','MODA'),('PITCH2',114.24,'V/OCT 2',None),('INTFM',131.54,'FM 2>1','INTFM')]),
 (118.3,[('SHAPE2',96.94,'SHAPE 2','SHAPE2'),('MODB',114.24,'MACRO','MODB'),('RATIO',131.54,'RATIO','RATIO')])]:
    for n,x,l,a in items:port(n,x,y,l,a,'right')
for n,x,y,l in [('OUT1',63.6,102.5,'MAIN'),('OUT2',78.64,102.5,'OSC 2'),('PULSE',63.6,118.3,'PULSE'),('FOLD',78.64,118.3,'FOLD')]:
    port(n,x,y,l,output=True)
led('PEAK_LIGHT',CENTER,102.5);led('PULSE_LIGHT',CENTER,118.3)

# Validate physical geometry before emitting files.
for n,(x,y) in P.items():
    r=D[n]/2
    assert min(x-r,y-r,W-x-r,H-y-r)>=.3,(n,x,y)
    sx,sy,sw,sh=SCREEN
    dx=max(sx-x,0,x-sx-sw);dy=max(sy-y,0,y-sy-sh)
    assert hypot(dx,dy)>=r+.25,(n,'screen collision')
for a,b in combinations(P,2):
    dist=hypot(P[a][0]-P[b][0],P[a][1]-P[b][1])
    # Smallest intentional neighbor gap is the LED just above a button.
    assert dist>=(D[a]+D[b])/2+.20,(a,b,dist)
assert len(P)==55 and sum(n.endswith('_LIGHT') for n in P)==9
assert sum(n.endswith('_INPUT') for n in P)==12 and sum(n.endswith('_OUTPUT') for n in P)==4
assert sum('_ATT_' in n for n in P)==8
for n in P:
    if n.endswith('_ATT_PARAM'):
        jack=n.replace('_ATT_PARAM','_INPUT')
        assert hypot(P[n][0]-P[jack][0],P[n][1]-P[jack][1])-(D[n]+D[jack])/2>=2.6
# Control labels can't be under a neighboring control.
FONT_DIR=Path('/usr/share/fonts/truetype/dejavu')
fonts={}
for key,f in [('normal','DejaVuSansCondensed-Bold.ttf'),('secondary','DejaVuSansCondensed.ttf'),('logo','DejaVuSans.ttf')]:
    font=TTFont(FONT_DIR/f)
    fonts[key]=(font,font.getGlyphSet(),font.getBestCmap(),font['head'].unitsPerEm)
def glyph_text(text,x,y,size,style,color):
    font,glyphs,cmap,units=fonts[style]
    sc=size/units
    widths=[glyphs[cmap[ord(c)]].width*sc for c in text]
    cur=x-sum(widths)/2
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
    return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{fill}"'+(f' stroke="{stroke}" stroke-width="{sw}"' if stroke else '')+'/>'
def line(x1,y1,x2,y2,c,sw=.20):
    return f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="{c}" stroke-width="{sw}" stroke-linecap="round"/>'
def circle(x,y,r,fill,stroke=None,sw=.2):
    return f'<circle cx="{x}" cy="{y}" r="{r}" fill="{fill}"'+(f' stroke="{stroke}" stroke-width="{sw}"' if stroke else '')+'/>'
themes=[
    ('MetchaGemina','#222326','#eeeff0','#d1d4d7','#55575b','#e9f0fa',False),
    ('Mono','#f1eadd','#242527','#403b36','#c4bcb0','#8d531e',False),
    ('Grid','#121d21','#edf2f2','#d3e2e2','#35484c','#62e6d5',True),
]
for file,bg,fg,secondary,divider,accent,grid in themes:
    items=[rect(0,0,W,H,bg)]
    # Recessed display; the dynamic LCD fills the inner face.
    x,y,w,h=SCREEN
    items.append(rect(x-.65,y-.65,w+1.3,h+1.3,'#0c0e0f',1.45,divider,.34))
    items.append(rect(x,y,w,h,'#050505',.7))
    # Pure: quiet horizontal divisions. Mono: only distinguish outputs.
    # Grid: subtle graph-like alignment, restrained low contrast.
    if file!='Mono':
        items.extend([line(6,54.5,61.8,54.5,divider),line(80.44,54.5,W-6,54.5,divider),
                      line(6,80.25,W-6,80.25,divider),line(6,96,W-6,96,divider)])
    if grid:
        items.extend(line(x,59,x,79.7,divider,.13) for x in [21.2,38.05,54.2,71.12,88,104.8,122.05])
        items.extend(line(x,81.2,x,95.3,divider,.13) for x in [33.0,58.3,83.9,109.5])
        items.extend(line(x,97.3,x,127.6,divider,.13) for x in [19.35,36.65,105.6,122.9])
    items.append(rect(56.3,97.45,29.64,29.1,'none',1.3,divider,.24))
    for n,(x,y) in P.items():
        if n.endswith('_LIGHT'):items.append(circle(x,y,1.1,'#101416',divider,.24))
    for t,x,y,size,style in LABELS:
        color=accent if t=='CLICK FOR MENU' else secondary if style=='secondary' else fg
        items.append(glyph_text(t,x,y,size,style,color))
    (ROOT/f'res/{file}.svg').write_text(svg(W,H,''.join(items)))
# No inactive legacy skins in the package.
for file in ['Stealth','Cream','Blue','Light']:
    (ROOT/f'res/{file}.svg').unlink(missing_ok=True)
# Quiet hardware, universal for all three themes. White indicator on every knob.
C=ROOT/'res/components'
def emit(name,d,s): (C/(name+'.svg')).write_text(svg(d,d,s))
for name,d in [('Knob',12.0),('KnobBig',16.4),('KnobMacro',16.4),('Trim',5.6)]:
    c=d/2
    s=circle(c,c,c-.05,'#0b0e11','#777d81',.22)+circle(c,c,c-.5,'#34393c','#575e63',.22)
    s+=circle(c,c,c-.85,'#34383b')
    s+=line(c,c*.18,c,c*.60,'#f1f3f5',.38 if d>7 else .24)
    emit(name,d,s)
d=12.8;c=d/2
emit('Encoder',d,circle(c,c,c-.05,'#111416','#55595b',.18)+circle(c,c,c-.5,'#c7c9c8','#f0f0ee',.28)+circle(c,c,c-.9,'#bfc1c0')+line(c,.95,c,2.05,'#444a4c',.35))
# Button frames: neutral matte, no competing colors.
for state,color in [(0,'#363a3e'),(1,'#73797d')]:
    d=5.7;c=d/2
    emit('Button_'+str(state),d,circle(c,c,c-.04,'#111416','#777c80',.18)+circle(c,c,c-.42,color,'#4e5357',.18))
d=7.6;c=d/2
emit('Jack',d,circle(c,c,3.69,'#1b1e20','#85898c',.2)+circle(c,c,3.05,'#d4d7d6','#e6e8e7',.16)+circle(c,c,2.14,'#090b0c','#555a5c',.2))
out=['// Generated by tools/make_panel.py; millimeters.','#pragma once','#include <rack.hpp>','namespace L {']
for n,(x,y) in P.items():out.append(f'static const rack::math::Vec {n}({x:.3f}f, {y:.3f}f);')
for n,(x,y,w,h) in [('SCREEN',SCREEN),('SCREEN_MENU',SCREEN_MENU)]:
    out.append(f'static const rack::math::Rect {n}(rack::math::Vec({x:.3f}f, {y:.3f}f), rack::math::Vec({w:.3f}f, {h:.3f}f));')
out.append('}')
(ROOT/'src/layout.hpp').write_text('\n'.join(out)+'\n')
print(f'Generated 3 panels; validated {len(P)} control/port/LED centers and collision clearance.')
