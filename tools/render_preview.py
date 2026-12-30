"""Render the existing panel + original control vector assets, no Rack GUI required.
Screen shows the static GEMINA startup logo using the module’s own LCD glyphs; not a screenshot.
"""
from pathlib import Path
import json, re, subprocess, sys
from PIL import Image, ImageDraw, ImageFont
root=Path(__file__).resolve().parents[1]
out=Path(sys.argv[1]) if len(sys.argv)>1 else root/'preview'
out.mkdir(parents=True,exist_ok=True)
panels=[('Pure','MetchaGemina'),('Mono','Mono'),('Grid','Grid')]
led_rgb=re.search(r'THEME_LED_RGB\[\]\s*=\s*\{([^}]+)\}',(root/'src/Usability.hpp').read_text())[1]
led_colors=[f'#{int(v,16):06x}' for v in led_rgb.split(',')]
lcd_rgb=re.search(r'THEME_LCD_RGB\[\]\s*=\s*\{([^}]+)\}',(root/'src/Usability.hpp').read_text())[1]
lcd_colors=[f'#{int(v,16):06x}' for v in lcd_rgb.split(',')]
def mix(a,b,x):
 return '#'+''.join(f'{round(int(a[i:i+2],16)*(1-x)+int(b[i:i+2],16)*x):02x}' for i in (1,3,5))
glyphs = [[int(v,16) for v in group.split(',')] for group in re.findall(r'\{(0x[0-9a-fA-Fx,]+)\}',(root/'src/LcdFont.hpp').read_text())]
assert len(glyphs) == 95
for theme,(name,base) in enumerate(panels):
 accent=lcd_colors[theme];bg=mix('#050505',accent,.036)
 s=(root/f'res/{base}.svg').read_text().split('</svg>')[0]
 for n,X,Y in re.findall(r'Vec (\w+)\(([\d.]+)f, ([\d.]+)f\)',(root/'src/layout.hpp').read_text()):
  x,y=float(X),float(Y)
  if n.endswith('_LIGHT'):
   color=led_colors[theme]
   s+=f'<circle cx="{x}" cy="{y}" r=".88" fill="{color}" opacity=".72"/>';continue
  k='Jack' if re.search('INPUT|OUTPUT',n) else 'Trim' if '_ATT_' in n else 'KnobBig' if re.search('PITCH_PARAM',n) else 'Encoder' if 'PRESET_ENCODER' in n else 'KnobMacro' if 'MACRO_PARAM' in n else 'Knob' if re.search('FINE|SHAPE|FM2_TO_1|FOLD_PARAM|RATIO_PARAM',n) else 'Button_0'
  t=(root/f'res/components/{k}.svg').read_text();w,h=[float(re.search(fr'{att}="([\d.]+)',t)[1]) for att in ['width','height']]
  s+=f'<g transform="translate({x-w/2} {y-h/2})">'+re.split(r'<svg[^>]*>',t)[1].split('</svg>')[0]+'</g>'
 layout=(root/'src/layout.hpp').read_text()
 sx,sy,sw,sh=map(float,re.search(r'SCREEN\(rack::math::Vec\(([\d.]+)f, ([\d.]+)f\), rack::math::Vec\(([\d.]+)f, ([\d.]+)f\)\)',layout).groups())
 s+=f'<rect x="{sx}" y="{sy}" width="{sw}" height="{sh}" rx=".6" fill="{bg}"/>'
 # Match FLcd::drawIntro at the settled phase, after the light sweep.
 pitch=min(sw*.92/47,sh*.86/16)
 dot=pitch*.84
 x0=sx+(sw-47*pitch)/2
 y0=sy+(sh-15.5*pitch)/2
 for ci,ch in enumerate(' GEMINA '):
  for y,row in enumerate(glyphs[ord(ch)-32]):
   for x in range(5):
    on=bool(row & (16>>x))
    px=x0+(ci*6+x)*pitch
    py=y0+(4.25+y)*pitch
    s+=f'<rect x="{px:.4f}" y="{py:.4f}" width="{dot:.4f}" height="{dot:.4f}" fill="{accent}" opacity="{1 if on else .08}"/>'
 s+='</svg>' 
 svg=out/f'{base}.svg'; svg.write_text(s)
 png=out/f'{base}.png'; subprocess.run(['inkscape',str(svg),'--export-filename='+str(png),'--export-width=900'],check=True,capture_output=True)
# Composite for the three new themes.
boxes=[Image.open(out/f'{base}.png').convert('RGB') for _,base in panels]
w,h=boxes[0].size
canvas=Image.new('RGB',(3*w+96,h+160),'#14171c')
draw=ImageDraw.Draw(canvas);font='/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
title=ImageFont.truetype(font,34);label=ImageFont.truetype(font,25)
version=json.loads((root/'plugin.json').read_text())['version']
draw.text((24,16),f'METCHA GEMINA {version}  /  PURE · MONO · GRID',font=title,fill='#f3f5f7')
for i,((name,_),img) in enumerate(zip(panels,boxes)):
 x=24+i*(w+24);y=72
 canvas.paste(img,(x,y));draw.text((x+4,y+h+10),name,font=label,fill='#f3f5f7')
canvas.save(out/'themes.png')
