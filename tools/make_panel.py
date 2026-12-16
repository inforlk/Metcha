#!/usr/bin/env python3
"""Panel de Metcha Gemina (28 HP): pantalla en el centro, colores planos y formas geométricas grandes.
Uso: python3 tools/make_panel.py  -> res/MetchaGemina.svg, res/components/*.svg, res/preview.svg, src/layout.hpp"""
import json, math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import metcha_letters as ML
import paneltext as LT
from fontTools.ttLib import TTFont

NAME = sys.argv[1] if len(sys.argv) > 1 else "GEMINA"
HERE = os.path.dirname(os.path.abspath(__file__))
FONTP = os.environ.get("FONT", os.path.join(HERE, "fonts", "ChakraPetch-Bold.ttf"))
LT.FONT = TTFont(FONTP); LT.GS = LT.FONT.getGlyphSet(); LT.CMAP = LT.FONT.getBestCmap(); LT.HMTX = LT.FONT["hmtx"]
LT.CAPU = LT.FONT["OS/2"].sCapHeight; LT.COND = 0.92; LT.TRACK = 0.06
OUT = os.environ.get("OUT", os.path.join(HERE, "..", "res"))
os.makedirs(OUT + "/components", exist_ok=True)
W, H = 142.24, 128.5
CX = W / 2
def mir(x): return W - x
C = dict(bg="#1d1f23", ink="#f2f1ec", dark="#1d1f23", acc=os.environ.get("ACC", "#ff5a1f"), acc2="#ffb21f",
         band="#e3e2dc", mute="#7c8189", ledring="#55585d")
CAP, CAPS = 1.9, 1.35
R_KNOB, R_BIG, R_ENC, R_TRIM, R_JACK, R_BTN, R_LED = 6.0, 8.2, 6.4, 3.2, 3.8, 2.85, 1.45

# ------------------------------------------------------------------ posiciones (mm), espejo respecto al centro
P = {}
LCD = (36.0, 11.5, mir(36.0), 33.5)
SCREEN = (38.6, 14.1, mir(38.6), 30.9)
BX, BY = [11.0, 24.5], [16.0, 29.0]
LM = [("WAVEBANK", "TABLE", "SAVE"), ("SYNCPULSE", "SYNC", "STEP"), ("MODA", "AUX", "MORPH"), ("MULTI", "CYCLE", "LOAD")]
RM = [("COMBO", "JOIN", None), ("TILT", "TILT", "DRIVE"), ("DELAY", "ECHO", None), ("PERCDECAY", "DETUNE", "DECAY")]
for i, (k, _, _) in enumerate(LM): P[k + "_PARAM"] = (BX[i % 2], BY[i // 2])
for i, (k, _, _) in enumerate(RM): P[k + "_PARAM"] = (mir(BX[1 - i % 2]), BY[i // 2])
Y2, Y3 = 48.5, 67.5
P["RED_LIGHT"] = (CX, 37.2)
P["ENC_PARAM"] = (CX, Y2 + 0.5)
P["COARSE_PARAM"], P["RATIO_PARAM"] = (16.0, Y2 + 2.0), (mir(16.0), Y2 + 2.0)
P["FINE_PARAM"], P["INTFM_PARAM"] = (35.0, Y2), (mir(35.0), Y2)
P["SHAPE1_PARAM"], P["SHAPE2_PARAM"] = (51.5, Y2), (mir(51.5), Y2)
P["FOLD_PARAM"], P["MODB_PARAM"] = (47.0, Y3), (mir(47.0), Y3)
P["LFO_PARAM"] = (CX, Y3 + 1.5); P["LFO1_LIGHT"], P["LFO2_LIGHT"] = (CX - 2.4, Y3 - 3.6), (CX + 2.4, Y3 - 3.6)
for k, x, m in (("CHORD", 13.0, False), ("PERC", 27.0, False), ("QUANT", 13.0, True), ("INTSYNC", 27.0, True)):
    xx = mir(x) if m else x
    P[k + "_PARAM"] = (xx, Y3 + 1.5); P[k + "_LIGHT"] = (xx, Y3 - 3.6)
# franja de jacks
YR = [90.0, 104.0, 118.0]
XC = [19.5, 45.0]
LEFT = [("PITCH1_INPUT", None, "V/OCT 1"), ("SYNC_INPUT", None, "SYNC"),
        ("SHAPE1_INPUT", "SHAPE1_ATT_PARAM", "SHAPE"), ("FM1_INPUT", "FM1_ATT_PARAM", "FM"),
        ("FOLDCV_INPUT", "FOLDCV_ATT_PARAM", "FOLD"), ("FOLD_INPUT", None, "FOLD IN")]
RIGHT = [("PITCH2_INPUT", None, "V/OCT 2"), ("MODA_INPUT", "MODA_ATT_PARAM", "AUX"),
         ("SHAPE2_INPUT", "SHAPE2_ATT_PARAM", "SHAPE"), ("INTFM_INPUT", "INTFM_ATT_PARAM", "FM 2>1"),
         ("RATIO_INPUT", "RATIO_ATT_PARAM", "RATIO"), ("MODB_INPUT", "MODB_ATT_PARAM", "MACRO")]
JLAB = {}
for side, items in ((-1, LEFT), (1, RIGHT)):
    for i, (j, t, lab) in enumerate(items):
        cx = XC[i % 2] if side < 0 else mir(XC[i % 2]); y = YR[i // 2]
        JLAB[j] = (lab, t, cx)
        if t: P[t] = (cx + 4.3 * side, y); P[j] = (cx - 4.3 * side, y)
        else: P[j] = (cx, y)
OB = (CX - 13.0, 82.0, CX + 13.0, 125.5)
OX, OY = [CX - 6.0, CX + 6.0], [91.0, 111.0]
for i, n in enumerate(["OUT1_OUTPUT", "OUT2_OUTPUT", "PULSE_OUTPUT", "FOLD_OUTPUT"]): P[n] = (OX[i % 2], OY[i // 2])
P["PEAK_LIGHT"], P["PULSE_LIGHT"] = (CX, OY[0] - 5.2), (CX, OY[1] - 5.2)
Y_BAND = 79.0

# ------------------------------------------------------------------ dibujo
o = []
def T(s, x, top, col, anchor="middle", cap=CAP): o.append(LT.text(s, x, top, col, anchor, cap)[0])
def poly(pts, fill, op=1.0):
    o.append(f'<path d="M' + " L".join(f"{x:.3f},{y:.3f}" for x, y in pts) + f' Z" fill="{fill}" fill-opacity="{op}"/>')
def both(pts, fill, op=1.0): poly(pts, fill, op); poly([(mir(x), y) for x, y in pts], fill, op)
def ln(x1, y1, x2, y2, col, w=0.35):
    o.append(f'<line x1="{x1:.3f}" y1="{y1:.3f}" x2="{x2:.3f}" y2="{y2:.3f}" stroke="{col}" stroke-width="{w}"/>')

def panel():
    o.clear()
    o.append(f'<rect width="{W}" height="{H}" fill="{C["bg"]}"/>')
    # formas grandes: dos "alas" en ángulo que nacen de la pantalla y bajan hacia los osciladores
    both([(0, 38.5), (54.5, 38.5), (60.0, 44.0), (60.0, 77.0), (0, 77.0)], C["acc"])
    both([(0, 9.5), (6.0, 9.5), (6.0, 36.5), (0, 36.5)], C["acc"], 0.0)
    # chevrons de la parte superior (bandas finas, 45º)
    for i in range(4):
        x = 4.0 + i * 2.6
        both([(x, 3.0), (x + 1.3, 3.0), (x + 4.3, 6.0), (x + 3.0, 6.0)], C["acc"])
    # bloque central detrás del encoder / fold / macro, en negro un poco más claro
        # franja de jacks
    o.append(f'<rect x="0" y="{Y_BAND}" width="{W}" height="{H-Y_BAND}" fill="{C["band"]}"/>')
    both([(0, Y_BAND), (14.0, Y_BAND), (10.0, Y_BAND + 4.0), (0, Y_BAND + 4.0)], C["acc"])
    # pantalla
    x0, y0, x1, y1 = LCD
    o.append(f'<rect x="{x0}" y="{y0}" width="{x1-x0:.2f}" height="{y1-y0}" fill="#0a0a0b"/>')
    o.append(f'<path d="M{x0},{y0+4} V{y0} H{x0+4} M{x1-4:.2f},{y0} H{x1:.2f} V{y0+4} M{x0},{y1-4} V{y1} H{x0+4} M{x1-4:.2f},{y1} H{x1:.2f} V{y1-4}" '
             f'fill="none" stroke="{C["acc"]}" stroke-width="0.6"/>')
    # botones de menú
    for k, lab, alt in LM + RM:
        x, y = P[k + "_PARAM"]
        T(lab, x, y + R_BTN + 0.8, C["ink"])
        if alt: T(alt, x, y + R_BTN + 0.8 + CAP + 0.5, C["acc2"] if alt in ("SAVE", "STEP", "MORPH", "LOAD") else C["acc"], cap=CAPS)
    # mandos sobre las alas (texto oscuro) y en el centro (texto claro)
    for k, s in (("FINE", "FINE"), ("SHAPE1", "SHAPE"), ("SHAPE2", "SHAPE"), ("INTFM", "FM 2>1")):
        x, y = P[k + "_PARAM"]; T(s, x, y + R_KNOB + 1.1, C["dark"])
    for k, s in (("COARSE", "PITCH"), ("RATIO", "RATIO")):
        x, y = P[k + "_PARAM"]; T(s, x, y + R_BIG + 1.0, C["dark"])
    for k, s in (("FOLD", "FOLD"), ("MODB", "MACRO")):
        x, y = P[k + "_PARAM"]; T(s, x, y + R_KNOB + 1.1, C["dark"])
    ex, ey = P["ENC_PARAM"]; T("PRESET", ex, ey + R_ENC + 1.0, C["acc2"], cap=CAPS)
    for k, s in (("CHORD", "CHORD"), ("PERC", "PERC"), ("QUANT", "QUANT"), ("INTSYNC", "SYNC 1")):
        x, y = P[k + "_PARAM"]; T(s, x, y + R_BTN + 0.9, C["dark"])
    x, y = P["LFO_PARAM"]; T("LFO", x, y + R_BTN + 0.9, C["ink"])
    # jacks
    for j, (lab, t, cx) in JLAB.items():
        x, y = P[j]; T(lab, cx, y + R_JACK + 1.0, C["dark"])
        if t:
            tx = P[t][0]; a, b = sorted((x, tx))
            ra = R_TRIM if a == tx else R_JACK; rb = R_TRIM if b == tx else R_JACK
            ln(a + ra + 0.5, y, b - rb - 0.5, y, C["dark"], 0.35)
    bx0, by0, bx1, by1 = OB; c = 3.0
    poly([(bx0 + c, by0), (bx1 - c, by0), (bx1, by0 + c), (bx1, by1), (bx0, by1), (bx0, by0 + c)], C["dark"])
    for n, s in zip(["OUT1_OUTPUT", "OUT2_OUTPUT", "PULSE_OUTPUT", "FOLD_OUTPUT"], ["MAIN", "OSC 2", "PULSE", "FOLD"]):
        x, y = P[n]; T(s, x, y + R_JACK + 1.0, C["ink"])
    T("OUT", CX, by1 - 3.4, C["acc"], cap=CAPS)
    for k, (x, y) in P.items():
        if "LIGHT" in k:
            o.append(f'<circle cx="{x:.3f}" cy="{y:.3f}" r="{R_LED}" fill="#1a1b1e" stroke="{C["ledring"]}" stroke-width="0.2"/>')
    ML.out.clear()
    ML.text(NAME, W / 2, 7.6, 6.0, track=0.95, weight=1.4, fill=C["ink"])
    return "".join(o + ML.out)

# ------------------------------------------------------------------ componentes: negros, planos
doc = ML.svg_doc
def knob(R, capr, ptr="#f2f1ec", skirt="#0d0e10"):
    c = R
    s = [f'<circle cx="{c}" cy="{c}" r="{R-0.05:.3f}" fill="{skirt}"/>']
    for i in range(24):
        a = math.radians(i * 15)
        s.append(f'<line x1="{c+math.cos(a)*(capr+0.3):.3f}" y1="{c+math.sin(a)*(capr+0.3):.3f}" x2="{c+math.cos(a)*(R-0.3):.3f}" y2="{c+math.sin(a)*(R-0.3):.3f}" stroke="#24262a" stroke-width="0.35"/>')
    s.append(f'<circle cx="{c}" cy="{c}" r="{capr:.3f}" fill="#1b1c1f" stroke="#33363b" stroke-width="0.25"/>')
    s.append(f'<line x1="{c}" y1="{c-capr*0.2:.3f}" x2="{c}" y2="{c-R+0.3:.3f}" stroke="{ptr}" stroke-width="{max(0.55, R*0.1):.3f}"/>')
    return doc("".join(s), 2 * R, 2 * R)
def encoder(R):
    """Encoder de presets: blanco (como los botones), estriado gris y marca naranja."""
    c = R; s = [f'<circle cx="{c}" cy="{c}" r="{R-0.05}" fill="#d9d8d2" stroke="#8d8f93" stroke-width="0.2"/>']
    for i in range(40):
        a = math.radians(i * 9)
        s.append(f'<line x1="{c+math.cos(a)*(R-1.0):.3f}" y1="{c+math.sin(a)*(R-1.0):.3f}" x2="{c+math.cos(a)*(R-0.25):.3f}" y2="{c+math.sin(a)*(R-0.25):.3f}" stroke="#9a9b9f" stroke-width="0.35"/>')
    s.append(f'<circle cx="{c}" cy="{c}" r="{R-1.3:.3f}" fill="#f2f1ec"/><circle cx="{c}" cy="{c-R+2.4:.3f}" r="0.55" fill="#1d1f23"/>')
    return doc("".join(s), 2 * R, 2 * R)
def jack(R=3.8):
    c = R
    hexp = " ".join(f"{c+R*math.cos(math.radians(30+60*i)):.3f},{c+R*math.sin(math.radians(30+60*i)):.3f}" for i in range(6))
    return doc(f'<polygon points="{hexp}" fill="#c8c9cb" stroke="#7d8084" stroke-width="0.2"/>'
               f'<circle cx="{c}" cy="{c}" r="{R*0.62:.3f}" fill="#9a9da1"/><circle cx="{c}" cy="{c}" r="{R*0.48:.3f}" fill="#050505"/>', 2 * R, 2 * R)
def button(R, col, pressed=False):
    c = R
    s = (f'<circle cx="{c}" cy="{c}" r="{R-0.05}" fill="#0d0e10"/><circle cx="{c}" cy="{c}" r="{R*0.72:.3f}" fill="{col}"/>')
    if pressed: s += f'<circle cx="{c}" cy="{c}" r="{R*0.72:.3f}" fill="#000" fill-opacity="0.3"/>'
    return doc(s, 2 * R, 2 * R)
comp = {"Knob.svg": knob(R_KNOB, 4.0), "KnobBig.svg": knob(R_BIG, 5.6), "KnobMacro.svg": knob(R_KNOB, 4.0, "#ffb21f"),
        "Encoder.svg": encoder(R_ENC), "Trim.svg": knob(R_TRIM, 2.2), "Jack.svg": jack(R_JACK),
        "Button_0.svg": button(R_BTN, "#f2f1ec"), "Button_1.svg": button(R_BTN, "#f2f1ec", True),
        }
for k, v in comp.items(): open(f"{OUT}/components/{k}", "w").write(v)
pan = panel()
open(f"{OUT}/MetchaGemina.svg", "w").write(doc(pan, W, H))
with open(os.path.join(HERE, "..", "src", "layout.hpp"), "w") as f:
    f.write("// Generado por tools/make_panel.py (mm)\n#pragma once\n#include <rack.hpp>\nnamespace L {\n")
    for k, (x, y) in P.items(): f.write(f"static const rack::math::Vec {k}({x:.3f}f, {y:.3f}f);\n")
    x0, y0, x1, y1 = SCREEN
    f.write(f"static const rack::math::Rect SCREEN(rack::math::Vec({x0:.3f}f, {y0:.3f}f), rack::math::Vec({x1-x0:.3f}f, {y1-y0:.3f}f));\n}}\n")

def inner(s): return s.split(">", 2)[2].rsplit("</svg>", 1)[0]
def place(name, x, y, R, rot=0):
    return f'<g transform="translate({x-R:.3f},{y-R:.3f}) rotate({rot},{R},{R})">{inner(comp[name])}</g>'
LEDC = {"RED": "#ff5a1f", "INTSYNC": "#5dff8a", "CHORD": "#ff5a1f", "QUANT": "#5dff8a", "LFO1": "#5dff8a", "LFO2": "#5dff8a",
        "PERC": "#5dff8a", "PEAK": "#ffe94a", "PULSE": "#ffe94a"}
FR = {"COARSE_PARAM": 0.25, "FINE_PARAM": 0.5, "INTFM_PARAM": 0.769, "RATIO_PARAM": 0.5, "SHAPE1_PARAM": 0.7,
      "SHAPE2_PARAM": 0.5, "FOLD_PARAM": 0.298, "MODB_PARAM": 0.5}   # como patches/Gemina Basic.vcv
KN = {k: -149.4 + 298.8 * v for k, v in FR.items()}
LIT = {"QUANT", "PEAK", "PULSE", "LFO1", "LFO2"}
import font5x7
pv = [pan]
sx0, sy0, sx1, sy1 = SCREEN; sw, sh = sx1 - sx0, sy1 - sy0
pitch = min(sw * 0.92 / 47, sh * 0.86 / 16); dz = pitch * 0.84
x0, y0 = sx0 + (sw - 47 * pitch) / 2, sy0 + (sh - 15.5 * pitch) / 2
for r, line in enumerate(os.environ.get("LCD", "1:Basic3|jn: mult").split("|")):
    for ci, ch in enumerate(line.ljust(8)[:8]):
        rows = font5x7.G[ch]
        for yy in range(7):
            for xx in range(5):
                pv.append(f'<rect x="{x0+(ci*6+xx)*pitch:.3f}" y="{y0+(r*8.5+yy)*pitch:.3f}" width="{dz:.3f}" height="{dz:.3f}" '
                          f'fill="#ff8a3d" fill-opacity="{1 if rows[yy][xx] == "#" else 0.06}"/>')
for k, (x, y) in P.items():
    n = k.split("_")[0]
    if "LIGHT" in k: pv.append(f'<circle cx="{x}" cy="{y}" r="1.15" fill="{LEDC[n]}" fill-opacity="{1 if n in LIT else 0.18}"/>')
    elif k.endswith(("_INPUT", "_OUTPUT")): pv.append(place("Jack.svg", x, y, R_JACK))
    elif "ATT" in k: pv.append(place("Trim.svg", x, y, R_TRIM, -149.4 if n in ("SHAPE1", "SHAPE2", "MODB") else 149.4))
    elif k in ("COARSE_PARAM", "RATIO_PARAM"): pv.append(place("KnobBig.svg", x, y, R_BIG, KN[k]))
    elif k == "ENC_PARAM": pv.append(place("Encoder.svg", x, y, R_ENC))
    elif k == "MODB_PARAM": pv.append(place("KnobMacro.svg", x, y, R_KNOB, KN[k]))
    elif k in KN: pv.append(place("Knob.svg", x, y, R_KNOB, KN[k]))
    else: pv.append(place("Button_0.svg", x, y, R_BTN))
open(os.path.join(HERE, "preview.svg"), "w").write(doc("".join(pv), W, H))
print("ok", OUT)
