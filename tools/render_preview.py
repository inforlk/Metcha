"""Render the existing panel + original control vector assets, no Rack GUI required.
Screen contents are a static illustration of the Easy LCD; not a screenshot.
"""
from pathlib import Path
import re, subprocess, sys
from PIL import Image, ImageDraw, ImageFont
root=Path(__file__).resolve().parents[1]
out=Path(sys.argv[1]) if len(sys.argv)>1 else root/'preview'
out.mkdir(parents=True,exist_ok=True)
panels=[('Pure','MetchaGemina'),('Mono','Mono'),('Grid','Grid')]
led_rgb=re.search(r'THEME_LED_RGB\[\]=\{([^}]+)\}',(root/'src/Usability.hpp').read_text())[1]
led_colors=[f'#{int(v,16):06x}' for v in led_rgb.split(',')]
lcd_rgb=re.search(r'THEME_LCD_RGB\[\]=\{([^}]+)\}',(root/'src/Usability.hpp').read_text())[1]
lcd_colors=[f'#{int(v,16):06x}' for v in lcd_rgb.split(',')]
def mix(a,b,x):
 return '#'+''.join(f'{round(int(a[i:i+2],16)*(1-x)+int(b[i:i+2],16)*x):02x}' for i in (1,3,5))
for theme,(name,base) in enumerate(panels):
 accent=lcd_colors[theme];secondary=mix(accent,'#ffffff',.4);muted=mix(secondary,'#050505',.25);bg=mix('#050505',accent,.036)
 s=(root/f'res/{base}.svg').read_text().split('</svg>')[0]
 for n,X,Y in re.findall(r'Vec (\w+)\(([\d.]+)f, ([\d.]+)f\)',(root/'src/layout.hpp').read_text()):
  x,y=float(X),float(Y)
  if n.endswith('_LIGHT'):
   color=led_colors[theme]
   s+=f'<circle cx="{x}" cy="{y}" r=".88" fill="{color}" opacity=".72"/>';continue
  k='Jack' if re.search('INPUT|OUTPUT',n) else 'Trim' if '_ATT_' in n else 'KnobBig' if re.search('COARSE|RATIO_PARAM',n) else 'Encoder' if 'ENC_PARAM' in n else 'KnobMacro' if 'MODB_PARAM' in n else 'Knob' if re.search('FINE|SHAPE|INTFM|FOLD_PARAM',n) else 'Button_0'
  t=(root/f'res/components/{k}.svg').read_text();w,h=[float(re.search(fr'{att}="([\d.]+)',t)[1]) for att in ['width','height']]
  s+=f'<g transform="translate({x-w/2} {y-h/2})">'+re.split(r'<svg[^>]*>',t)[1].split('</svg>')[0]+'</g>'
 layout=(root/'src/layout.hpp').read_text()
 sx,sy,sw,sh=map(float,re.search(r'SCREEN\(rack::math::Vec\(([\d.]+)f, ([\d.]+)f\), rack::math::Vec\(([\d.]+)f, ([\d.]+)f\)\)',layout).groups())
 s+=f'<rect x="{sx}" y="{sy}" width="{sw}" height="{sh}" rx=".6" fill="{bg}"/>'
 s+=f'<g font-family="DejaVu Sans" fill="{accent}"><text x="{sx+1.6}" y="{sy+3.4}" font-size="2.6" fill="{secondary}">JOIN</text><text x="{sx+sw-1.6}" y="{sy+3.4}" font-size="2.3" text-anchor="end" fill="{muted}">MENU</text><text x="{sx+1.6}" y="{sy+12.0}" font-size="5.6">Solo</text><text x="{sx+1.6}" y="{sy+18.7}" font-size="2.9" fill="{secondary}">1: Basic1   2: Harm1</text></g></svg>'
 svg=out/f'{base}.svg'; svg.write_text(s)
 png=out/f'{base}.png'; subprocess.run(['inkscape',str(svg),'--export-filename='+str(png),'--export-width=900'],check=True,capture_output=True)
# Composite for the three new themes.
boxes=[Image.open(out/f'{base}.png').convert('RGB') for _,base in panels]
w,h=boxes[0].size
canvas=Image.new('RGB',(3*w+96,h+160),'#14171c')
draw=ImageDraw.Draw(canvas);font='/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
title=ImageFont.truetype(font,34);label=ImageFont.truetype(font,25)
draw.text((24,16),'METCHA GEMINA 2.0.0  /  PURE · MONO · GRID',font=title,fill='#f3f5f7')
for i,((name,_),img) in enumerate(zip(panels,boxes)):
 x=24+i*(w+24);y=72
 canvas.paste(img,(x,y));draw.text((x+4,y+h+10),name,font=label,fill='#f3f5f7')
canvas.save(out/'themes.png')
