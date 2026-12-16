"""Texto del panel convertido a trazados (fontTools). make_panel.py elige la fuente.
Todas las medidas en mm."""
from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen

FONT = GS = CMAP = HMTX = CAPU = None   # los asigna make_panel.py
CAP = 1.85
COND = 0.92                     # condensado horizontal
TRACK = 0.04                    # espaciado extra entre letras (en alturas de mayúscula)

def width(s, cap=CAP):
    sc = cap / CAPU
    adv = sum(HMTX[CMAP[ord(c)]][0] for c in s)
    return (adv + TRACK * CAPU * (len(s) - 1)) * sc * COND

def text(s, x, top, col, anchor="middle", cap=CAP):
    sc = cap / CAPU; w = width(s, cap)
    x0 = {"middle": x - w / 2, "start": x, "end": x - w}[anchor]
    base = top + cap
    pen = SVGPathPen(GS); gx = 0
    for c in s:
        g = CMAP[ord(c)]
        GS[g].draw(TransformPen(pen, (sc * COND, 0, 0, -sc, x0 + gx * sc * COND, base)))
        gx += HMTX[g][0] + TRACK * CAPU
    sw = 0.09 if cap >= CAP else 0.06          # un poco de peso, igual en todo el panel
    return f'<path fill="{col}" stroke="{col}" stroke-width="{sw}" stroke-linejoin="round" d="{pen.getCommands()}"/>', (x0, x0 + w)

